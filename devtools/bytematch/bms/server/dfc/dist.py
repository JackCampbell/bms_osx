#!/usr/bin/env python3
"""Instruction distance (mnemonic+operands, difflib) of every named function in objs vs retail.
usage: dist.py [-v] [-f REGEX] obj.o ..."""
import difflib, os, re, sys
SRC = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..'))
sys.path.insert(0, os.path.join(SRC, 'devtools/bytematch/bms/server'))
sys.path.insert(0, os.path.join(SRC, 'devtools/bytematch/bms/linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes
from mnemdiff import insns
SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
args = sys.argv[1:]
verbose = '-v' in args
pat = None
if '-f' in args:
    i = args.index('-f'); pat = re.compile(args[i + 1]); del args[i:i + 2]
args = [a for a in args if a != '-v']
R = load_retail(SO)
for o in args:
    tot = 0; ex = 0; n = 0; rows = []
    for fn in obj_functions(o):
        if pat and not pat.search(fn['name']):
            continue
        locs = R['names'].get(fn['name'], [])
        if not locs:
            continue
        addr, size = locs[0]
        rb = retail_bytes(R, addr, size)
        n += 1
        a = [(x[1], x[2]) for x in insns(fn['code'], True)]
        b = [(x[1], x[2]) for x in insns(rb, True)]
        m = sum(bl.size for bl in difflib.SequenceMatcher(a=a, b=b, autojunk=False).get_matching_blocks())
        d = len(a) + len(b) - 2 * m
        if d == 0 and fn['size'] == size:
            ex += 1; continue
        tot += d
        rows.append((d, fn['size'], size, fn['name']))
    print(f'{os.path.basename(o)}: exact {ex}/{n} dist {tot}')
    if verbose:
        for r in sorted(rows):
            print('  %4d %5d %5d %s' % r)
