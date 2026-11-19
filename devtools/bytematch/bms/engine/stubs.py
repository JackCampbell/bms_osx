#!/usr/bin/env python3
"""List missed functions much smaller than their retail counterpart (stubs / unwritten code).
usage: stubs.py <res.json> <retail map (ADDR NAME SIZE ...)> [ratio=0.6] [minbytes=48]"""
import json, sys, subprocess
res, mp = sys.argv[1], sys.argv[2]
ratio = float(sys.argv[3]) if len(sys.argv) > 3 else 0.6
minb = int(sys.argv[4]) if len(sys.argv) > 4 else 48
size = {}
for l in open(mp):
    if l.startswith('#'): continue
    p = l.split('\t') if '\t' in l else l.split()
    if len(p) >= 3:
        try: size[int(p[0], 16)] = (p[1], int(p[2]))
        except ValueError: pass
names = {}
rows = []
for f in json.load(open(res)):
    if f['status'] == 'exact' or not f.get('retail'): continue
    a = int(f['retail'], 16)
    if a not in size: continue
    rn, rs = size[a]
    if rs - f['size'] >= minb and f['size'] <= ratio * rs:
        rows.append((rs - f['size'], f['obj'], f['name'], f['size'], rs, f['retail']))
rows.sort(reverse=True)
dem = subprocess.run(['c++filt'], input='\n'.join(r[2] for r in rows), capture_output=True, text=True).stdout.split('\n')
for r, d in zip(rows, dem):
    print(f'{r[0]:6d} {r[1]:28s} ours {r[3]:5d} retail {r[4]:5d} {r[5]} {d[:110]}')
print(len(rows), 'functions,', sum(r[0] for r in rows), 'bytes short', file=sys.stderr)
