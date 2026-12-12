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

    def test_packer_name_and_record_addresses(self):
        for tool, base, first_name, first_map in (
                ("bspzip", 0x400000, 0x3c484, 0x4d008),
                ("bsppack", 0x10000000, 0x39434, 0x49008)):
            with self.subTest(tool=tool):
                image = bytearray(0x4d600)
                for i in range(60):
                    name = first_name + 8 * i
                    image[name:name + 3] = f"n{i:02d}".encode()
                    pack_into("<I", image, first_map + 8 + 24 * i, base + name)
                names, maps, _ = map_targets(image, base, tool)
                self.assertEqual(names["n00"], first_name)
                self.assertEqual(maps[first_map + 12], ("n00", 12))
                with self.assertRaises(ValueError):
                    map_targets(image, base)

    def test_interleaved_reader_addresses(self):
        # Move the three trailing pointer slots into the record sequence.
        pointers = {0x41068: 0x28062d0, 0x4151c: 0x545790, 0x41520: 0x2bd5460}
        for slot, target in pointers.items():
            self.image[slot:slot] = (self.base + target).to_bytes(4, "little")
        _, maps, actual = map_targets(self.image, self.base)
        self.assertEqual(actual, pointers)
        self.assertEqual(maps[0x4106c], ("n04", 0))
        self.assertEqual(maps[0x41524], ("n54", 0))

    def test_reject_duplicate_and_missing_name(self):
        for addr in (0, self.base + 0x31464):
            with self.subTest(addr=addr), self.assertRaises(ValueError):
                pack_into("<I", self.image, 0x41028, addr)
                map_targets(self.image, self.base)

    def test_reject_changed_fields(self):
        self.image[0x41014] = 1
        with self.assertRaisesRegex(ValueError, "Unexpected BSP record"):
            map_targets(self.image, self.base)
