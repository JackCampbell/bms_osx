#!/usr/bin/env python3
"""One line per function: compiled symbol (regex) vs a retail address, EXACT or the number of
differing disassembly lines (lane.py diff without the listing).

usage: diffsum.py <obj.o> <symbol-regex> <0xaddr> [<symbol-regex> <0xaddr> ...]
"""
import difflib, re, sys

import lane
from lane import fm

R = fm.load_retail(lane.RETAIL)
sizes = {f['addr']: f['size'] for t in lane.lane_tus() for f in t['fns']}
fns = fm.obj_functions(sys.argv[1])
args = sys.argv[2:]
for sym, a in zip(args[::2], args[1::2]):
    addr = int(a, 16)
    cands = [fn for fn in fns if re.search(sym, fn['name'])]
    if not cands:
        print(f'{a} {sym}: no such symbol')
        continue
    fn = cands[0]
    size = sizes.get(addr, fn['size'])
    rb = fm.retail_bytes(R, addr, size)
    if size == fn['size'] and fm.masked_eq(rb, fn['code'], fn['mask']):
        print(f'{a} {fn["name"]}: EXACT')
        continue
    x, y = lane.dis(fn['code']), lane.dis(rb, addr)
    sm = difflib.SequenceMatcher(None, [lane.norm(s) for s in x], [lane.norm(s) for s in y])
    nd = sum(max(i2 - i1, j2 - j1) for op, i1, i2, j1, j2 in sm.get_opcodes() if op != 'equal')
    print(f'{a} {fn["name"]}: ours {fn["size"]} retail {size}, {nd} lines differ')
