#!/usr/bin/env python3
"""bag.py over every near miss of a render.sh/tu.sh result: how many normalized instructions
differ per function (registers, stack slots, GOT offsets and branch targets ignored), so misses
whose instructions already match retail (layout or register choice only) can be skipped.

usage: bagall.py -m <togl|shaderapidx9|dbg|dx9> <result.json> [--min-size N] [--regs]
Prints retail size, our size, differing instruction count (sum of |retail - ours| per normalized
instruction), object and name, largest retail size first.
"""
import argparse, collections, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fdiff import LIB, BIN, mapfile, dis, load_retail, obj_functions, retail_bytes
from bag import norm

OBJDIRS = {'togl': ['togl/obj_r'], 'shaderapidx9': ['materialsystem/shaderapidx9/obj_r'],
           'dbg': ['materialsystem/stdshaders/obj_rd', 'materialsystem/shaderlib/obj_c'],
           'dx9': ['materialsystem/stdshaders/obj_r', 'materialsystem/shaderlib/obj_c']}
SRC = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', '..'))

ap = argparse.ArgumentParser()
ap.add_argument('-m', required=True, choices=LIB)
ap.add_argument('json')
ap.add_argument('--min-size', type=int, default=0)
ap.add_argument('--regs', action='store_true')
a = ap.parse_args()
lib = LIB[a.m]
R = load_retail(f'{BIN}/{lib}.so', [mapfile(lib)])
miss = [f for f in json.load(open(a.json)) if f['status'] == 'named_diff']
byobj = collections.defaultdict(set)
for f in miss:
    byobj[f['obj']].add(f['name'])
rows = []
for obj, names in byobj.items():
    path = next((os.path.join(SRC, d, obj) for d in OBJDIRS[a.m] if os.path.exists(os.path.join(SRC, d, obj))), None)
    if not path:
        continue
    for fn in obj_functions(path):
        if fn['name'] not in names or fn['name'] not in R['names']:
            continue
        addr, size = R['names'][fn['name']][0]
        if size < a.min_size:
            continue
        ours = collections.Counter(k for k in (norm(x, a.regs) for x in dis(fn['code'], True)) if k)
        ret = collections.Counter(k for k in (norm(x, a.regs) for x in dis(retail_bytes(R, addr, size), True)) if k)
        d = sum(abs(ret[k] - ours[k]) for k in set(ours) | set(ret))
        rows.append((size, fn['size'], d, obj, fn['name']))
for size, osz, d, obj, name in sorted(rows, reverse=True):
    print(f'{size:6d} {osz:6d} {d:5d}  {obj:28s} {name[:100]}')
