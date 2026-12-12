import csv
from pathlib import Path
import struct
import tempfile
import unittest

import raw_pe


def image():
    # Minimal x86 PE with one code section and a four-byte overlay.
    data = bytearray(1024)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 60, 128)
    struct.pack_into("<4sHHIIIHH", data, 128, b"PE\0\0", 0x14c, 1, 123, 0, 0, 224, 0x102)
    struct.pack_into("<H", data, 152, 0x10b)
    struct.pack_into("<III", data, 152 + 28, 0x400000, 4096, 512)
    struct.pack_into("<II", data, 152 + 56, 8192, 512)
    struct.pack_into("<I", data, 152 + 92, 16)
    struct.pack_into("<8sIIII", data, 376, b".text", 512, 4096, 512, 512)
    return data + b"tail"


class RawTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.retail = Path(temp.name, "reference.exe")
        self.build = Path(temp.name, "test.exe")
        self.retail.write_bytes(image())

    def compare(self):
        row = dict(group="survey", filename="test.exe", missing_input="no compiler")
        return raw_pe.compare(row, self.retail, self.build)

    def test_full_image(self):
        self.build.write_bytes(image())
        self.assertEqual(self.compare()["status"], "exact")
        for offset in [136, 512, -1]:
            changed = image()
            changed[offset] ^= 1
            self.build.write_bytes(changed)
            result = self.compare()
            self.assertEqual(result["status"], "different")
            self.assertEqual(result["different_bytes"], 1)
            self.assertEqual(result["text_differences"], int(offset == 512))
            self.assertEqual(result["section_status"], "different" if offset == 512 else "identical")
        self.build.write_bytes(image()[:-4])
        self.assertEqual(self.compare()["different_bytes"], 4)

    def test_section_metadata(self):
        data = image()
        data[376:384] = b".rdata\0\0"
        struct.pack_into("<II", data, 152 + 96, 4096, 40)
        struct.pack_into("<II", data, 152 + 96 + 6 * 8, 4160, 28)
        struct.pack_into("<IIII", data, 576 + 12, 2, 32, 4224, 640)
        data[640:644] = b"RSDS"
        self.retail.write_bytes(data)
        for offset in (516, 580, 644, 663):
            data[offset] ^= 1
        self.build.write_bytes(data)
        result = self.compare()
        self.assertEqual(result["section_status"], "metadata-only")
        self.assertEqual(result["status"], "different")
        # Section layout, debug record type, signature, path, and padding still count.
        for offset in (384, 588, 640, 664, 1023):
            changed = data.copy()
            changed[offset] ^= 1
            self.build.write_bytes(changed)
            self.assertEqual(self.compare()["section_status"], "different")

    def test_compiler_feature_counts_are_section_differences(self):
        data = image()
        data[376:384] = b".rdata\0\0"
        struct.pack_into("<II", data, 152 + 96 + 6 * 8, 4160, 28)
        # IMAGE_DEBUG_TYPE_VC_FEATURE records compiler and security option counts.
        struct.pack_into("<IIII", data, 576 + 12, 12, 20, 4224, 640)
        self.retail.write_bytes(data)
        data[580] ^= 1
        data[640] ^= 1
        self.build.write_bytes(data)
        self.assertEqual(self.compare()["section_status"], "different")

    def test_missing_invalid_and_same_file(self):
        result = self.compare()
        self.assertEqual(result["status"], "missing")
        self.assertEqual(result["section_status"], "unavailable")
        self.build.write_bytes(b"")
        result = self.compare()
        self.assertEqual(result["status"], "invalid")
        self.assertEqual(result["section_status"], "unavailable")
        self.build.unlink()
        self.build.symlink_to(self.retail)
        with self.assertRaises(ValueError):
            self.compare()

    def test_inventory(self):
        with raw_pe.TARGETS.open() as f:
            rows = list(csv.DictReader(f, delimiter="\t"))
        self.assertEqual(len(rows), len({r["filename"].lower() for r in rows}))
        self.assertEqual(sum(r["group"] == "survey" for r in rows), 84)
        self.assertTrue(all(r["missing_input"] != "-" for r in rows if r["project"] == "-"))
