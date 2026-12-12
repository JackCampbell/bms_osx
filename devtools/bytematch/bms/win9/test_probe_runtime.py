import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from probe_runtime import check_speex_sections, probe, raw_pe, record, vorbis_differences


class RuntimeProbeTest(unittest.TestCase):
    def test_speex_retail_configuration_is_local(self):
        module = probe.build.speex_module()
        self.assertIn("/GS-", module["cl"])
        self.assertIn("/OPT:ICF", module["link"])
        self.assertIn("/DYNAMICBASE", module["link"])
        self.assertNotIn("tier1", [lib.get("project") for lib in module["libs"]])
        self.assertNotIn("tier0", [lib.get("implib") for lib in module["libs"]])
        self.assertTrue(module["file_libs"][0]["path"].endswith("libspeex/Release/libspeex.lib"))
        default = probe.build.M.module("vaudio_speex")
        self.assertIn("/GS", default["cl"])
        self.assertIn("/OPT:NOICF", default["link"])
        self.assertNotIn("BMS_WIN_SPEEX", default["defines"])

    def test_speex_rejects_wrong_import_library(self):
        with tempfile.TemporaryDirectory() as directory:
            archive = Path(directory) / "tier0.lib"
            archive.write_bytes(b"wrong SDK revision")
            with patch.dict(os.environ, BMS_SPEEX_TIER0_LIB=str(archive)):
                with self.assertRaisesRegex(ValueError, "tier0 import library"):
                    probe.build.speex_tier0(Path(directory))

    def test_speex_requires_exact_raw_sections(self):
        original = {".text": bytes(0x1aa00), ".data": b"a", ".reloc": b"b"}
        for section in original:
            with self.subTest(section=section):
                changed = bytearray(original[section])
                changed[-1] ^= 1
                with self.assertRaisesRegex(ValueError, "raw .* bytes differ"):
                    check_speex_sections(original, {**original, section: bytes(changed)})

    def test_speex_rejects_matching_truncated_code(self):
        with self.assertRaisesRegex(ValueError, "code size"):
            check_speex_sections({".text": b""}, {".text": b""})

    def test_video_project_also_builds_quicktime(self):
        video = record(raw_pe.TARGETS, "bin/video_services.dll")
        quicktime = record(raw_pe.TARGETS, "bin/video_quicktime.dll")
        self.assertEqual(video["project"], quicktime["project"])
        self.assertEqual(video["group"], "survey")
        self.assertEqual(video["missing_input"], "-")

    def test_decoder_ranges_count_every_differing_byte(self):
        code = bytes(0x1000)
        other = bytearray(code)
        for offset in (0x9ef, 0x9f0, 0xcbf, 0xcc0, 0xd1f, 0xd20, 0xf2f, 0xf30):
            other[offset] = 1
        self.assertEqual(vorbis_differences(code, other), (2, 2, 4))

    def test_reject_incomplete_or_different_sized_code(self):
        for sizes in ((0xf2f, 0xf2f), (0x1000, 0x1001)):
            with self.assertRaises(ValueError):
                vorbis_differences(bytes(sizes[0]), bytes(sizes[1]))
