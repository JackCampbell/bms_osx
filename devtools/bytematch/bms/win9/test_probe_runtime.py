import unittest

from probe_runtime import probe, raw_pe, record, speex_rva, vorbis_differences


class RuntimeProbeTest(unittest.TestCase):
    def test_speex_retail_configuration_is_local(self):
        module = probe.build.speex_module()
        self.assertIn("/GS-", module["cl"])
        self.assertIn("/OPT:ICF", module["link"])
        self.assertIn("/DYNAMICBASE", module["link"])
        self.assertNotIn("tier1", [lib.get("project") for lib in module["libs"]])
        self.assertTrue(module["file_libs"][0]["path"].endswith("libspeex/Release/libspeex.lib"))
        default = probe.build.M.module("vaudio_speex")
        self.assertIn("/GS", default["cl"])
        self.assertIn("/OPT:NOICF", default["link"])
        self.assertNotIn("BMS_WIN_SPEEX", default["defines"])

    def test_speex_release_moves_once(self):
        self.assertEqual(speex_rva(0xcdbf), 0xcdbf)
        self.assertEqual(speex_rva(0xcdc0), 0xcdd0)
        self.assertEqual(speex_rva(0xd160), 0xcdc0)
        self.assertEqual(speex_rva(0xd170), 0xd170)
        span = range(0xcdc0, 0xd170)
        self.assertEqual(sorted(map(speex_rva, span)), list(span))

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
