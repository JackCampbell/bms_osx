#!/usr/bin/env python3
"""Retail functions of a lane TU that no function of its object covers, with our functions that
cover nothing (candidates for the diff).

usage: missing.py <link> [obj.o]      (default object: game/client/obj_ccl/<TU basename>.o)
"""
import os, sys

import lane
from lane import fm

link = int(sys.argv[1])
tu = next(t for t in lane.lane_tus() if t['link'] == link)
TREE = os.path.abspath(os.path.join(lane.HERE, '../../../..'))
obj = sys.argv[2] if len(sys.argv) > 2 else os.path.join(
    TREE, 'game/client/obj_ccl', os.path.splitext(os.path.basename(tu['path']))[0] + '.o')
R = fm.load_retail(lane.RETAIL)
fns = fm.obj_functions(obj)
used = set()
for f in tu['fns']:
    rb = fm.retail_bytes(R, f['addr'], f['size'])
    hit = next((i for i, fn in enumerate(fns)
                if fn['size'] == f['size'] and fm.masked_eq(rb, fn['code'], fn['mask'])), None)
    if hit is None:
        print(f"  retail 0x{f['addr']:x} {f['size']:6d} {f.get('name') or ''}")
    else:
        used.add(hit)
print('unused compiled functions:')
for i, fn in enumerate(fns):
    if i not in used:
        print(f"  {fn['size']:6d} {fn['name']}")
