#!/usr/bin/env python3
"""Read the VPK spans for the .vcs inputs listed in the shader warm-up table."""
import argparse
import collections
import re
import struct
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('stage', type=Path)
parser.add_argument('--read', action='store_true')
args = parser.parse_args()
wanted = {name.encode() for name in re.findall(r'"(?:vs|ps)" "([^"]+)"',
          (args.stage / 'bms/glbaseshaders_osx.cfg').read_text())}
for index in args.stage.glob('*/*_dir.vpk'):
    data = index.read_bytes()
    magic, version, tree_size = struct.unpack_from('<3I', data)
    assert magic == 0x55aa1234 and version in (1, 2), index
    pos = 12 if version == 1 else 28

    def string():
        global pos
        end = data.index(0, pos)
        result = data[pos:end]
        pos = end + 1
        return result

    ranges = collections.defaultdict(list)
    while extension := string():
        while folder := string():
            while name := string():
                _, count, archive, offset, size, end = struct.unpack_from('<IHHIIH', data, pos)
                assert end == 0xffff, index
                pos += 18 + count
                if extension == b'vcs' and name in wanted and archive != 0x7fff:
                    ranges[archive].append((offset, size))
    for archive, spans in ranges.items():
        chunk = index.with_name(index.name.replace('_dir.vpk', f'_{archive:03d}.vpk'))
        print(chunk, len(spans), sum(n for _, n in spans))
        if args.read:
            with chunk.open('rb') as content:
                for offset, length in sorted(spans):
                    content.seek(offset)
                    content.read(length)
