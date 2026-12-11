"""Regression tests for the i386 TEXTREL modules. Run with python3 test_nonpic.py."""
import struct
import unittest

import fnmatch_named as match


class NonPicTests(unittest.TestCase):
    def test_imports(self):
        # A loader-resolved call holds -4 in the file. The dynamic symbol
        # identifies the callee even if the next instruction has no name.
        for typ, kind, addend in [(match.R_386_PC32, 'branch', -4), (match.R_386_32, 'abs', 0)]:
            with self.subTest(kind=kind):
                retail = {'T': {'defs': {}, 'dynamic': {0x102: (typ, 'foo')}}}
                fn = {'refs': [(2, 4, kind, 'foo', 0)]}
                body = struct.pack('<2xi', addend)
                self.assertEqual(match.target_misses(retail, fn, 0x100, body), ([], []))
                bad, _ = match.target_misses(retail, fn, 0x100, struct.pack('<2xi', addend + 4))
                self.assertEqual(bad[0][-1], 'dynamic')
                retail['T']['dynamic'][0x102] = (typ, 'bar')
                bad, _ = match.target_misses(retail, fn, 0x100, body)
                self.assertEqual(bad[0][-1], 'dynamic')

    def test_absolute_address(self):
        retail = {'T': {'got': None, 'defs': {'data': {0x2000}}, 'dynamic': {},
                        'at': {}, 'starts': [], 'full': True}}
        fn = {'refs': [(0, 4, 'abs', 'data', 4)]}
        self.assertEqual(match.target_misses(retail, fn, 0x100, struct.pack('<I', 0x2004)), ([], []))
        bad, _ = match.target_misses(retail, fn, 0x100, struct.pack('<I', 0x2000))
        self.assertEqual(len(bad), 1)

    def test_literal_addressing(self):
        # Both references point at the same string, one absolute and one GOT-relative.
        retail = {'T': {'got': 0x3000, 'alloc': [(0x2000, b'one\0two\0')]}}
        literal = (b'one\0', True, [])
        fn = {'literals': [(0, literal, match.R_386_32), (4, literal, match.R_386_GOTOFF)]}
        self.assertEqual(match.literal_misses(retail, fn, struct.pack('<ii', 0x2000, -0x1000)), [])
        bad = match.literal_misses(retail, fn, struct.pack('<ii', 0x2004, -0x1000))
        self.assertEqual([row[0] for row in bad], [0])


if __name__ == '__main__':
    unittest.main()
