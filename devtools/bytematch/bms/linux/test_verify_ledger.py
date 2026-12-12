"""Exercise the independent ledger check with small ELF32 fixtures."""
from hashlib import sha256
from pathlib import Path
from struct import pack
import tempfile
import unittest

from verify_ledger import check_pair


def fixture(note=1, crc=2, padding=0, text=b'code'):
    names = b'\0.shstrtab\0.note.gnu.build-id\0.gnu_debuglink\0.text\0'
    sections = [
        (b'.shstrtab', 3, names),
        (b'.note.gnu.build-id', 7, pack('<III', 4, 20, 3) + b'GNU\0' + bytes([note]) * 20),
        (b'.gnu_debuglink', 1, b'a.dbg\0\0\0' + pack('<I', crc)),
        (b'.text', 1, text),
    ]
    count = len(sections) + 1
    header = pack('<16sHHIIIIIHHHHHH', b'\x7fELF\x01\x01\x01', 1, 3, 1, 0, 0, 52, 0,
                  52, 0, 0, 40, count, 1)
    table = bytes(40)
    data = bytes([padding])
    for name, typ, value in sections:
        offset = len(header) + 40 * count + len(data)
        table += pack('<10I', names.index(name), typ, 0, 0, offset, len(value), 0, 0, 1, 0)
        data += value
    return header + table + data


class LedgerTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.a = Path(temp.name, 'a')
        self.b = Path(temp.name, 'b')
        self.a.write_bytes(fixture())
        self.b.write_bytes(fixture(note=2, crc=3))
        self.row = dict(status='different', text_size_delta=0, file_diff_bytes=21, text_diff_bytes=0,
                        built_sha256=sha256(self.a.read_bytes()).hexdigest(),
                        retail_sha256=sha256(self.b.read_bytes()).hexdigest(),
                        different_section_contents_or_error='.gnu_debuglink,.note.gnu.build-id')

    def test_native_fields_are_still_a_failure(self):
        self.assertEqual(check_pair(self.row, self.a, self.b), [sha256(b'code').hexdigest()] * 2)
        with self.assertRaisesRegex(ValueError, 'expected different'):
            check_pair(dict(self.row, status='exact'), self.a, self.b)

    def test_header_or_padding_is_not_metadata(self):
        self.b.write_bytes(fixture(note=2, crc=3, padding=1))
        row = dict(self.row, file_diff_bytes=22, retail_sha256=sha256(self.b.read_bytes()).hexdigest())
        with self.assertRaisesRegex(ValueError, 'unexpected byte differences'):
            check_pair(row, self.a, self.b)

    def test_independent_bytes_and_counts(self):
        for key in ('built_sha256', 'retail_sha256', 'file_diff_bytes', 'text_diff_bytes'):
            with self.subTest(key=key), self.assertRaises(ValueError):
                check_pair(dict(self.row, **{key: 1}), self.a, self.b)
        with self.assertRaisesRegex(ValueError, 'same inode'):
            check_pair(self.row, self.a, self.a)


if __name__ == '__main__':
    unittest.main()
