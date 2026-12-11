"""Win32 VPC and relocation regression tests. Run from the checkout with unittest discover."""
import struct
import unittest

import manifest
import winmatch


class ProjectTest(unittest.TestCase):
    def test_dedicated_platform_sources(self):
        sources = {s["path"] for s in manifest.module("dedicated")["sources"]}
        self.assertIn("dedicated/sys_windows.cpp", sources)
        self.assertNotIn("dedicated/sys_linux.cpp", sources)

    def test_gameui2_sources(self):
        sources = manifest.module("gameui2/GameUI2.vpc")["sources"]
        self.assertEqual([], [s["path"] for s in sources if s.get("missing")])
        self.assertTrue({"gameui2/MainMenuMusic.cpp", "gameui2/Sys_Utils.cpp"}
                        <= {s["path"] for s in sources})


class SwitchImage:
    """An indexed jump, a return, one relocated target and a byte index table."""

    def __init__(self, start, index):
        self.start = start
        self.relocs = {start + 3, start + 8}
        self.data = (b"\xff\x24\x85" + struct.pack("<I", start + 8) + b"\xc3"
                     + struct.pack("<I", start + 7) + bytes([index, 0, 0, 0]))

    def read(self, va, n):
        return self.data[va - self.start:va - self.start + n]

    def u32(self, va):
        return struct.unpack("<I", self.read(va, 4))[0]

    def fields(self):
        return winmatch.pe_fields(self, self.start, len(self.data))


class SwitchTest(unittest.TestCase):
    def test_relocated_table_is_data(self):
        # The high byte of the first target looks like a CALL opcode at
        # one image base. Its apparent rel32 is the non-relocated index array.
        first = SwitchImage(0xe8001000, 0).fields()
        second = SwitchImage(0x10001000, 0).fields()
        self.assertEqual([(3, "abs"), (8, "abs")], [(o, k) for o, _, k, _ in first[1]])
        self.assertTrue(winmatch.compare(first, second))
        self.assertFalse(winmatch.compare(first, SwitchImage(0xe8001000, 1).fields()))


if __name__ == "__main__":
    unittest.main()
