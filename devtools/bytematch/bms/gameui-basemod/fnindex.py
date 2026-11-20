#!/usr/bin/env python3
"""Index of the retail functions in a GameUI range: address, size, vtable owners (class[slot] with the
base-class method the slot overrides), the decompile's string literals and a split of the decompile
into one file per function.

usage: fnindex.py <decompile.c> <lo> <hi> [--split DIR] [--classes A,B,...]
"""
import argparse, csv, json, os, re

LAYOUTS = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/GameUI.json'
CSV = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/GameUI.lnx.csv'

ap = argparse.ArgumentParser()
ap.add_argument('dec')
ap.add_argument('lo')
ap.add_argument('hi')
ap.add_argument('--split')
args = ap.parse_args()
lo, hi = int(args.lo, 16), int(args.hi, 16)

d = json.load(open(LAYOUTS))['classes']
names, sizes = {}, {}
for r in csv.DictReader(open(CSV)):
    a = int(r['address'], 16)
    names[a] = r['demangled'] or ''
    sizes[a] = int(r.get('size') or 0)


def slots(c, t=0):
    return [int(a, 16) if a.startswith('0x') else 0 for a in d[c]['tables'][t]['addrs']]


owner = {}
for c, v in d.items():
    for t in range(len(v['tables'])):
        s = slots(c, t)
        b = v['bases'][t][0] if t < len(v['bases']) and v['bases'][t] else None
        bs = slots(b) if (b in d and t == 0 and d[b]['tables']) else []
        for i, a in enumerate(s):
            if not (lo <= a < hi):
                continue
            if i < len(bs) and bs[i] == a:
                continue
            base = names.get(bs[i], '') if i < len(bs) else 'new'
            base = re.sub(r'\(.*', '', base).split('::')[-1] if base != 'new' else 'new'
            owner.setdefault(a, []).append(f'{c}[{i}{"" if t == 0 else "/t%d" % t}]{":" + base if base else ""}')

funcs = []
cur = None
for line in open(args.dec, errors='replace'):
    m = re.match(r'// ==== 0x([0-9a-f]+) (.*)', line)
    if m:
        cur = [int(m.group(1), 16), m.group(2), []]
        funcs.append(cur)
    elif cur:
        cur[2].append(line)
if args.split:
    os.makedirs(args.split, exist_ok=True)
for i, (a, n, body) in enumerate(funcs):
    if not (lo <= a < hi):
        continue
    nxt = funcs[i + 1][0] if i + 1 < len(funcs) else hi
    strs = []
    for s in re.findall(r'"((?:[^"\\]|\\.)*)"', ''.join(body)):
        if s not in strs:
            strs.append(s)
    nm = names.get(a) or ''
    print(f'0x{a:x} {nxt - a:5d} {",".join(owner.get(a, [])) or "-":60s} {nm[:40]:40s} {" | ".join(strs)[:160]}')
    if args.split:
        open(os.path.join(args.split, f'{a:x}.c'), 'w').write(f'// 0x{a:x} size {nxt - a} {" ".join(owner.get(a, []))} {nm}\n' + ''.join(body))
