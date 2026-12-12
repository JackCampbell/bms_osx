"""Small Scout vtables with local methods, secondary bases and external slots."""
from struct import pack
import unittest

from vtable_order import Image, R_386_RELATIVE, slots


def image(base, first, second):
    result = Image.__new__(Image)
    result.base = base
    result.ro_base = 0x100
    result.ro = b'1A\0'
    info = base + 32
    result.data = pack('<10I', 0, info, first, 0, 0xfffffffc, info, second, 0, 0, 0x100)
    result.relocs = {i: R_386_RELATIVE for i in (4, 8, 20, 24, 36)}
    result.relocs[12] = (1, '__cxa_pure_virtual')
    result.frames = {first: 105, second: 105}
    return result


class VtableOrderTests(unittest.TestCase):
    def setUp(self):
        self.built = image(0x2000, 0x400, 0x470)
        self.retail = image(0x3000, 0x470, 0x400)
        self.tables = [('_ZTV1A', 0, 32)]

    def rows(self):
        return list(slots(self.built, self.retail, self.tables))

    def test_equal_size_swap_and_rebased_rtti(self):
        self.assertEqual(self.rows(), [
            ('_ZTV1A', 8, 0x400, 0x470, 105, 105),
            ('_ZTV1A', 24, 0x470, 0x400, 105, 105),
        ])

    def test_size_changes_are_reported(self):
        self.retail.frames[0x400] = 110
        self.assertEqual(self.rows()[1][-2:], (105, 110))

    def test_relocation_symbol_changed(self):
        self.retail.relocs[12] = (1, 'other')
        with self.assertRaisesRegex(ValueError, 'relocation layout'):
            self.rows()

    def test_wrong_class(self):
        self.retail.ro = b'1AB\0'
        with self.assertRaisesRegex(ValueError, 'RTTI'):
            self.rows()

    def test_target_inside_function(self):
        self.retail.frames = {0x46f: 105, 0x400: 105}
        with self.assertRaisesRegex(ValueError, 'unwind range'):
            self.rows()

    def test_truncated_table(self):
        self.tables = [('_ZTV1A', 0, 44)]
        with self.assertRaisesRegex(ValueError, 'bounds'):
            self.rows()

    def test_invalid_relative_pointer(self):
        self.retail.data = self.retail.data[:4] + pack('<I', self.retail.base - 8) + self.retail.data[8:]
        with self.assertRaisesRegex(ValueError, 'outside section'):
            self.rows()


if __name__ == '__main__':
    unittest.main()
