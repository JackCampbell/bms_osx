#!/usr/bin/env python3
"""Check the full Linux ledger independently and emit the two linked .text hashes."""
import argparse
import csv
from hashlib import sha256
from io import BytesIO
from operator import ne
from pathlib import Path
import sys

from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile
from plan import read_modules


def metadata_ranges(elf):
    """Identify only the SHA-1 descriptor and CRC, never the surrounding fields."""
    note = elf.get_section_by_name('.note.gnu.build-id')
    link = elf.get_section_by_name('.gnu_debuglink')
    if not note or not link or note['sh_size'] != 36 or note.data()[:16] != bytes.fromhex(
            '040000001400000003000000474e5500'):
        raise ValueError('unexpected build ID or missing debug link')
    if link['sh_size'] != (link.data().index(b'\0') // 4) * 4 + 8:
        raise ValueError('unexpected debug link size')
    return note['sh_offset'] + 16, link['sh_offset'] + link['sh_size'] - 4


def check_pair(row, built, retail):
    if built.samefile(retail):
        raise ValueError('same inode')
    a, b = built.read_bytes(), retail.read_bytes()
    for data, key in ((a, 'built_sha256'), (b, 'retail_sha256')):
        if sha256(data).hexdigest() != row[key]:
            raise ValueError(f'incorrect {key}')
    expected = 'exact' if a == b else 'different'
    if row['status'] != expected:
        raise ValueError(f'expected {expected}')
    elves = [ELFFile(BytesIO(data)) for data in (a, b)]
    sections = [elf.get_section_by_name('.text') for elf in elves]
    if not all(sections):
        raise ValueError('missing .text')
    texts = [section.data() for section in sections]
    if not all(texts) or len(texts[0]) - len(texts[1]) != int(row['text_size_delta']):
        raise ValueError('missing or inconsistent .text')
    for key, pair in [('file_diff_bytes', (a, b)), ('text_diff_bytes', texts)]:
        if sum(map(ne, *pair)) + abs(len(pair[0]) - len(pair[1])) != int(row[key]):
            raise ValueError(f'incorrect {key}')
    if row['different_section_contents_or_error'] == '.gnu_debuglink,.note.gnu.build-id':
        start, crc = metadata_ranges(elves[0])
        if metadata_ranges(elves[1]) != (start, crc) or len(a) != len(b):
            raise ValueError('different file layout')
        if (a == b or a[:start] != b[:start] or a[start + 20:crc] != b[start + 20:crc]
                or a[crc + 4:] != b[crc + 4:]):
            raise ValueError('unexpected byte differences')
    return [sha256(data).hexdigest() for data in texts]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('ledger', type=Path)
    parser.add_argument('game', type=Path)
    parser.add_argument('retail', type=Path)
    args = parser.parse_args()
    files = [m['retail'] for m in read_modules(Path(__file__).with_name('modules.tsv'), want_all=True)]
    with args.ledger.open() as stream:
        rows = list(csv.DictReader(stream, delimiter='\t'))
    if [row['file'] for row in rows] != files:
        parser.error('expected the complete modules.tsv list in order')
    writer = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
    writer.writerow(['file', 'built_text_sha256', 'retail_text_sha256'])
    for row in rows:
        name = row['file']
        try:
            hashes = check_pair(row, args.game / name, args.retail / name)
        except (ELFError, OSError, ValueError, KeyError, TypeError) as exc:
            parser.error(f'{name}: {exc}')
        writer.writerow([name, *hashes])


if __name__ == '__main__':
    main()
