#!/usr/bin/env python3
"""Locate the retail address of compiled functions that were not found, from their found neighbours.

Functions keep their .text order within a TU, so a missing function sits in the retail gap between
the previous and next found functions of the same object. Prints, per missing function, the retail
functions (from the module's .lnx.csv) that start inside that gap, with their sizes.

usage: gaps.py <result.json> <module> [name-regex]
"""
import csv, json, re, sys

res, mod = sys.argv[1:3]
pat = re.compile(sys.argv[3] if len(sys.argv) > 3 else '.')
rows = json.load(open(res))
starts = []
for r in csv.DictReader(open(f'/Volumes/Storage/sco/bms-survey/symbols/out/26713286/{mod}.lnx.csv')):
    starts.append((int(r['address'], 16), int(r['size'])))
starts.sort()

byobj = {}
for r in rows:
    if r['section'] == '.text':
        byobj.setdefault(r['obj'], []).append(r)
for obj, fns in byobj.items():
    for i, r in enumerate(fns):
        if r['found'] or not pat.search(r['name']):
            continue
        lo = next((int(f['found_at'][0], 16) for f in reversed(fns[:i]) if f['found']), None)
        hi = next((int(f['found_at'][0], 16) for f in fns[i + 1:] if f['found']), None)
        cands = [(a, s) for a, s in starts if (lo is None or a > lo) and (hi is None or a < hi)]
        if lo is None or hi is None:
            cands = cands[:8] if lo is not None else cands[-8:]
        best = min(cands, key=lambda c: abs(c[1] - r['size']), default=None)
        print(f"{obj} {r['name']} size={r['size']} gap=({lo and hex(lo)},{hi and hex(hi)}) "
              f"best={best and hex(best[0])}:{best and best[1]} n={len(cands)}")
