"""Exercise the whole-file verdict independently of ELF section diagnostics."""
import hashlib
import os
from pathlib import Path
import tempfile
import unittest

from raw_hashes import compare


class RawHashTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.a = Path(directory.name) / 'ours'
        self.b = Path(directory.name) / 'retail'

    def test_missing(self):
        self.assertEqual(compare(self.a, self.b)[0], 'missing')
        self.a.write_bytes(b'abc')
        self.assertEqual(compare(self.a, self.b)[0], 'missing')

    def test_same_inode(self):
        self.a.write_bytes(b'abc')
        os.link(self.a, self.b)
        self.assertEqual(compare(self.a, self.b)[0], 'invalid')

    def test_every_byte_counts(self):
        self.a.write_bytes(b'abc')
        self.b.write_bytes(b'abc')
        digest = hashlib.sha256(b'abc').hexdigest()
        self.assertEqual(compare(self.a, self.b)[:3], ('exact', digest, digest))
        for data in (b'xbc', b'abd', b'abc\0', b'ab'):
            self.b.write_bytes(data)
            row = compare(self.a, self.b)
            self.assertEqual(row[0], 'different')
            self.assertEqual(row[5], 1)
            self.assertEqual(self.a.read_bytes(), b'abc')
            self.assertEqual(self.b.read_bytes(), data)


if __name__ == '__main__':
    unittest.main()
