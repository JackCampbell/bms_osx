import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import capstone

import probe_layout as layout
import probe_jpeg
from test_raw_pe import image


def text(data, relocs=()):
    section = layout.Text.__new__(layout.Text)
    section.data = data
    section.start = 0x401000
    section.relocs = {section.start + offset for offset in relocs}
    return section


class LayoutTest(unittest.TestCase):
    def test_jpeg_compares_every_byte_outside_coff_relocations(self):
        rows = [(0x401002, "_error_exit", "jerror.obj")]
        code = {("jerror.obj", "_error_exit"): (b"a" + bytes(4) + b"z", [(1, 4, "abs", "p")])}
        built = text(b"xxa1234z")
        result = probe_jpeg.compare_functions(built, text(b"a5678z"), rows, code, 0x401000)
        self.assertEqual((result["matched"], result["raw_differences"], result["shift"]), (1, 4, 2))
        result = probe_jpeg.compare_functions(built, text(b"a5678x"), rows, code, 0x401000)
        self.assertEqual((result["matched"], result["non_relocation_differences"]), (0, 1))
        with self.assertRaisesRegex(ValueError, "Object and linked body"):
            probe_jpeg.compare_functions(text(b"xxa1234x"), built, rows, code, 0x401000)
        with self.assertRaisesRegex(ValueError, "overlapping"):
            probe_jpeg.compare_functions(built, built, rows * 2, code, 0x401002)

    def test_text_relocations(self):
        data = image()
        struct.pack_into("<II", data, 152 + 96 + 5 * 8, 0x1100, 12)
        struct.pack_into("<IIHH", data, 768, 4096, 12, 0x3020, 0)
        section = layout.Text(data)
        self.assertEqual(section.relocs, {0x401020})
        with self.assertRaises(ValueError):
            section.read(section.start - 1, 1)
        struct.pack_into("<I", data, 772, 0)
        with self.assertRaises(ValueError):
            layout.Text(data)

    def test_operands(self):
        decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        a = text(bytes.fromhex("a1 00204000 e8 11000000 75 02 b8 e8010203"), [1])
        b = text(bytes.fromhex("a1 00304000 e8 22330000 75 04 b8 e8010204"), [1])

        def diff():
            return layout.address_bytes(a, b, a.start, b.start, len(a.data), decoder)

        self.assertEqual(diff(), (1, 3, 1))
        b.relocs.clear()
        self.assertEqual(diff(), (0, 3, 2))

    def test_order_and_overlap(self):
        pairs = [(200, 10), (100, 4), (104, 6), (104, 6), (110, 8), (115, 6)]
        self.assertEqual(layout.ordered_bytes(pairs), 18)
        self.assertEqual(layout.union_size(pairs), 31)
        self.assertEqual(layout.ordered_bytes([]), 0)

    def test_extra_locations_do_not_change_old_results(self):
        a, b = text(b"abc"), text(b"babc")
        rows = [dict(va=a.start+i, size=1, status="exact", retail=b.start+i+1, found=True)
                for i in range(3)]
        rows[1] = dict(va=a.start+1, size=1, status="unnamed",
                       found=True, found_unique=False, found_at=b.start)

        def counts():
            return layout.audit(rows, a, b)["bytes_and_counts"]

        c = counts()
        self.assertEqual((c["found_fixed"], c["outside_fixed"]), (3, 1))
        self.assertEqual((c["retail_union"], c["extra_union"]), (3, 1))
        self.assertEqual(rows[1]["found_at"], b.start)
        b.data = b"baxc"
        self.assertEqual(counts()["extra_candidates"], 0)
        b.data = b"babcc"
        rows[2]["retail"] += 1
        self.assertEqual(counts()["extra_candidates"], 0)
        rows[2]["va"] -= 1
        with self.assertRaises(ValueError):
            counts()

    def test_survey_counts_unique_starts_and_respects_map_sizes(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            mp = folder / "a.win.map.w2e"
            mp.write_text("0x10\ta\t3\n0x10\tb\t6\n0x40\tc\t10\n")
            entries = [dict(address="0x10", size=15), dict(address="0x20", size=3),
                       dict(address="0x30", size=4, method="objmatch-crt")]
            (folder / "a.win.json").write_text(json.dumps(entries))
            record = dict(maps=[str(mp)], retail="a.dll",
                          functions=[dict(status="near", found=True, retail=0x10, found_at=0x20)])
            self.assertEqual(layout.survey_gaps(folder, record, 0x20),
                             dict(unhit_bytes=16, unhit_starts=2, before_first=6))

    def test_sdk_requires_matching_nonrelocated_bytes(self):
        prefix = b"0123456789abcdef"
        body = b"z" * 64
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / ".\\S3TC___Win32_Release\\a.obj").touch()
            section = dict(norm=(prefix + bytes(4) + b"end", [(16, 4, "abs", "x")]))
            with patch.object(layout.winmatch, "coff_functions", return_value=[section]):
                def probe(suffix):
                    return layout.sdk_prefix(folder, text(body), text(prefix + b"abcd" + suffix + body), 64)

                self.assertEqual(probe(b"end")["aligned"], 0)
                with self.assertRaises(ValueError):
                    probe(b"err")
