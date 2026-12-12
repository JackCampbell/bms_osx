from struct import pack_into
import unittest

from probe_vbspinfo import map_targets


class BSPMapsTest(unittest.TestCase):
    def setUp(self):
        self.image = bytearray(0x41600)
        self.base = 0x400000
        for i in range(60):
            name = 0x31464 + 8 * i
            self.image[name:name + 3] = f"n{i:02d}".encode()
            pack_into("<I", self.image, 0x41010 + 24 * i, self.base + name)

    def test_map_field_identity(self):
        names, maps, pointers = map_targets(self.image, self.base)
        self.assertEqual(len(names), 60)
        self.assertEqual(maps[0x41014], ("n00", 12))
        self.assertEqual(maps[0x41020], ("n01", 0))
        self.assertEqual(len(pointers), 3)

    def test_reject_duplicate_and_missing_name(self):
        for addr in (0, self.base + 0x31464):
            with self.subTest(addr=addr), self.assertRaises(ValueError):
                pack_into("<I", self.image, 0x41028, addr)
                map_targets(self.image, self.base)

    def test_reject_changed_fields(self):
        self.image[0x41014] = 1
        with self.assertRaisesRegex(ValueError, "Unexpected BSP record"):
            map_targets(self.image, self.base)
