#!/usr/bin/env python3
"""Capture or read the currently resident pages of the read-only content depot (from lane
bms-r9-menuwarm). usage: map_pages.py capture|read <ranges.json>"""
import argparse
import ctypes
import itertools
import json
from pathlib import Path
import sys

import filecache

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('action', choices=('capture', 'read'))
parser.add_argument('list', type=Path)
args = parser.parse_args()
page = filecache.PAGE
spans = {}

if args.action == 'capture':
    def capture(path, address, size):
        count = (size + page - 1) // page
        vec = ctypes.create_string_buffer(count)
        if filecache.libc.mincore(address, size, vec):
            raise OSError(ctypes.get_errno(), str(path))
        pos = 0
        ranges = []
        for resident, pages in itertools.groupby(vec.raw, lambda flags: flags & 1):
            next_pos = pos + sum(1 for _ in pages) * page
            if resident:
                ranges.append((pos, min(size, next_pos) - pos))
            pos = next_pos
        if ranges:
            spans[str(path.relative_to(filecache.CONTENT))] = ranges

    filecache.each_mapping(filecache.CONTENT, capture)
    args.list.write_text(json.dumps(spans) + '\n')
else:
    spans = json.loads(args.list.read_text())
    for name, ranges in sorted(spans.items()):
        with (filecache.CONTENT / name).open('rb') as content:
            for offset, length in ranges:
                content.seek(offset)
                while length:
                    data = content.read(min(length, 1024**2))
                    if not data:
                        raise ValueError(f'truncated content file {name}')
                    length -= len(data)
print(sum(length for ranges in spans.values() for _, length in ranges), 'bytes in', len(spans), 'content files')
