#!/usr/bin/env python3
"""Verify the build ID and CRC of debug companions produced by the Linux build."""
import argparse
import csv
from pathlib import Path
import sys
import zlib

from layout import info
from plan import read_modules


def check(binary):
    metadata = info(binary)
    name, crc = metadata['debuglink'] or ('', '')
    build_id = metadata['build_id']
    if not name or Path(name).name != name or not build_id:
        return 'invalid debug link or ID', name, build_id, crc
    debug = binary.with_name(name)
    if not debug.is_file():
        return 'missing companion', name, build_id, crc
    if info(debug)['build_id'] != build_id:
        return 'different build ID', name, build_id, crc
    checksum = 0
    with debug.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1 << 20), b''):
            checksum = zlib.crc32(chunk, checksum)
    if checksum.to_bytes(4, 'little').hex() != crc:
        return 'different CRC', name, build_id, crc
    return 'verified', name, build_id, crc


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('game', type=Path)
    ap.add_argument('--all', action='store_true', help='include video_services')
    args = ap.parse_args()
    modules = read_modules(Path(__file__).with_name('modules.tsv'), want_all=args.all)
    writer = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
    writer.writerow(['file', 'status', 'companion', 'build_id', 'crc_bytes_le'])
    verified = 0
    for module in modules:
        name = module['retail']
        binary = args.game / name
        row = check(binary) if binary.is_file() else ('missing build', '', '', '')
        writer.writerow([name, *row])
        verified += row[0] == 'verified'
    print(f'{verified}/{len(modules)} debug companions verified', file=sys.stderr)
    return int(verified != len(modules))


if __name__ == '__main__':
    sys.exit(main())
