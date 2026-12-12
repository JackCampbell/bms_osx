import struct
import unittest

import linked_gaps as gaps


def sample(base, text, bodies, names):
    image = gaps.Image.__new__(gaps.Image)
    image.base = base
    image.text = text
    image.bodies = {base + i: text[i:i + n] for i, n in bodies}
    image.names = {key: {base + i} for key, i in names.items()}
    image.got = 0x9000
    image.plt = range(0x800, 0x900)
    image.data = [(0x4000, 0x6000, '.rodata'), (0x6000, 0x8000, '.data')]
    return image


class LinkedTests(unittest.TestCase):
    def test_repeated_names_and_conflicts(self):
        left = {'a': {1}, 'b': {1}, 'c': {2}, 'd': {3}, 'e': {4, 5}}
        right = {'a': {11}, 'b': {12}, 'c': {13}, 'd': {13}, 'e': {14}}
        self.assertEqual(gaps.unique_pairs(left, right), {})
        self.assertEqual(gaps.unique_pairs({'a': {1}, 'b': {1}}, {'a': {2}, 'b': {2}}), {1: 2})

    def test_offset_partition_includes_padding_and_tail(self):
        a = sample(0x1000, b'xxabcde_', [(2, 5)], {'f': 2})
        b = sample(0x2000, b'abcde', [(0, 5)], {'f': 0})
        rows = list(gaps.compare(a, b))
        stats = gaps.summarize(a, b, rows)
        self.assertEqual(stats['raw'], 8)
        self.assertEqual(stats['identical_raw'], 5)
        self.assertEqual(stats['identical_moved'], 1)
        self.assertEqual(stats['outside_pairs_raw'], 3)
        self.assertEqual(rows[0]['aligned'], 0)
        rev = gaps.summarize(b, a, list(gaps.compare(b, a)))
        self.assertEqual(rev['raw'], 8)
        self.assertEqual(rev['outside_pairs_raw'], 3)

    def test_address_candidates_and_changed_literal(self):
        def make(base, disp, constant):
            code = (b'\x81\xc3' + struct.pack('<i', 0x9000 - base)
                    + b'\x8b\x83' + struct.pack('<i', disp)
                    + b'\xb8' + struct.pack('<I', constant) + b'\xc3')
            return sample(base, code, [(0, len(code))], {'f': 0})
        a = make(0x1000, -0x4000, 0x4200)
        b = make(0x2000, -0x4100, 0x4200)
        row, = gaps.compare(a, b)
        self.assertEqual((row['kind'], row['got'], row['data']), ('fields', 1, 1))
        for disp, literal in [(-0x4100, 0x4300), (-0x2000, 0x4200)]:
            row, = gaps.compare(a, make(0x2000, disp, literal))
            self.assertEqual(row['kind'], 'other')

    def test_branch_target_and_interior_jump(self):
        def make(n, jump, adjustment=0):
            code = b'\xe8' + struct.pack('<i', n + adjustment) + b'\xe9' + struct.pack('<i', jump)
            return sample(0x1000, code + n * b'\x90' + b'\xc3', [(0, 10), (10 + n, 1)],
                          {'caller': 0, 'dest': 10 + n})
        a, b = make(6, -10), make(8, -10)
        # The call lands five bytes before dest, so the target stays unconfirmed.
        row = next(gaps.compare(a, b))
        self.assertEqual((row['branch'], row['paired_branch']), (1, 0))
        a, b = make(6, -10, 5), make(8, -10, 5)
        self.assertEqual(next(gaps.compare(a, b))['paired_branch'], 1)
        self.assertEqual(next(gaps.compare(make(6, -10), make(8, -5)))['kind'], 'other')

    def test_shape_is_unique_among_remaining_ranges_only(self):
        code = b'\x90' * 23 + b'\xc3'
        a = sample(0x1000, code, [(0, 24)], {})
        b = sample(0x2000, code, [(0, 24)], {})
        self.assertEqual(gaps.pair(a, b), ({}, {0x1000: 0x2000}))
        c = sample(0x2000, code * 2, [(0, 24), (24, 24)], {})
        self.assertEqual(gaps.pair(a, c), ({}, {}))


if __name__ == '__main__':
    unittest.main()
