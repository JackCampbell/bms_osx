import unittest

from probe_datacache import map_fields


class MapFieldsTest(unittest.TestCase):
    def test_only_name_pointer_is_compared_separately(self):
        image = bytearray(range(40))
        expected = map_fields(image, 8)
        for offset in range(24):
            with self.subTest(offset=offset):
                changed = image.copy()
                changed[8 + offset] ^= 1
                self.assertEqual(map_fields(changed, 8) == expected, 8 <= offset < 12)

    def test_reject_truncated_record(self):
        with self.assertRaisesRegex(ValueError, "Truncated datamap"):
            map_fields(bytes(27), 4)
