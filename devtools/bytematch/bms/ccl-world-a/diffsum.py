#!/usr/bin/env python3
"""One line per function: compiled symbol (regex) vs a retail address, EXACT or the number of
differing disassembly lines (lane.py diff without the listing).

usage: diffsum.py <obj.o> <symbol-regex> <0xaddr> [<symbol-regex> <0xaddr> ...]
Env: SRV=1 compares against server_srv.so (sizes from its symbol table) instead of client.so.
"""
import difflib, os, re, subprocess, sys, tempfile


def mindiff(a, b):
    # Changed lines (max of each side per hunk) of a minimal diff; difflib's greedy matcher
    # misaligns long functions with repeated inlined blocks.
    with tempfile.TemporaryDirectory() as d:
        pa, pb = os.path.join(d, 'a'), os.path.join(d, 'b')
        open(pa, 'w').write('\n'.join(a) + '\n')
        open(pb, 'w').write('\n'.join(b) + '\n')
        out = subprocess.run(['diff', '--minimal', pa, pb], capture_output=True, text=True).stdout
    nd, nl, nr = 0, 0, 0
    for line in out.splitlines() + ['@']:
        if line.startswith('<'):
            nl += 1
        elif line.startswith('>'):
            nr += 1
        elif line != '---':
            nd += max(nl, nr)
            nl = nr = 0
    return nd

import lane
from lane import fm

if os.environ.get('SRV'):
    R = fm.load_retail(lane.SRV_RETAIL)
    sizes = {ad: s for ad, s in R['conf']}
else:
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
    nd = mindiff([lane.norm(s) for s in x], [lane.norm(s) for s in y])
    print(f'{a} {fn["name"]}: ours {fn["size"]} retail {size}, {nd} lines differ')
