#!/usr/bin/env python3
"""Compare installed Linux binaries with depot 362892 without modifying either tree."""
import argparse
import csv
import hashlib
import io
from pathlib import Path
import sys

from elftools.elf.elffile import ELFFile
from elftools.common.exceptions import ELFError

from plan import read_modules


def sections(data):
    elf = ELFFile(io.BytesIO(data))
    return {s.name: (s['sh_size'], s.data() if s['sh_type'] != 'SHT_NOBITS' else None)
            for s in elf.iter_sections() if s.name}


def differing_bytes(a, b):
    """Count unequal bytes at the same offset, including bytes past the shorter file."""
    return sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))


def compare(built, retail):
    """Only the whole-file digests determine identity. Sections explain failures."""
    files = [p.read_bytes() if p.is_file() else None for p in (built, retail)]
    a, b = [hashlib.sha256(data).hexdigest() if data is not None else '-' for data in files]
    if '-' in (a, b):
        missing = [name for name, digest in [('build', a), ('retail', b)] if digest == '-']
        return 'missing', a, b, '-', ','.join(missing), '-', '-'
    if built.samefile(retail):
        return 'invalid', a, b, '-', 'same file', '-', '-'
    if a == b:
        return 'exact', a, b, 0, '', 0, 0
    raw_diff = differing_bytes(*files)
    try:
        x, y = map(sections, files)
    except ELFError:
        return 'different', a, b, '-', 'invalid ELF', raw_diff, '-'
    changed = sorted(name for name in x.keys() | y.keys() if x.get(name) != y.get(name))
    delta = x.get('.text', (0,))[0] - y.get('.text', (0,))[0]
    text_diff = differing_bytes(*(s.get('.text', (0, b''))[1] or b'' for s in (x, y)))
    return ('different', a, b, delta, ','.join(changed) or 'headers or padding',
            raw_diff, text_diff)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('game', type=Path, help='root of the installed build')
    ap.add_argument('retail', type=Path, help='root of depot build 26713286')
    ap.add_argument('--all', action='store_true', help='also check the old video_services prebuilt')
    args = ap.parse_args()
    modules = read_modules(Path(__file__).with_name('modules.tsv'), want_all=args.all)
    writer = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
    writer.writerow(['file', 'status', 'built_sha256', 'retail_sha256', 'text_size_delta',
                     'different_section_contents_or_error', 'file_diff_bytes', 'text_diff_bytes'])
    exact = 0
    for m in modules:
        name = m['retail']
        row = compare(args.game / name, args.retail / name)
        writer.writerow([name, *row])
        exact += row[0] == 'exact'
    print(f'{exact}/{len(modules)} raw SHA-256 matches', file=sys.stderr)
    return int(exact != len(modules))


if __name__ == '__main__':
    sys.exit(main())
