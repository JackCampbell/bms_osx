#!/usr/bin/env python3
"""Compare the lane's manifest function lists with a round-3 name map.

usage: r3gaps.py [map]   (default: client.lnx.map.r3f)

For each lane TU, prints r3 map entries inside the TU's address range that the lane's function list
lacks (new boundaries the old map hid), lane functions r3 doesn't start a function at, and r3 names
of the lane's still-uncovered functions (from the last metric JSON when given as LANE_JSON).
"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lane  # noqa: E402

MAP = sys.argv[1] if len(sys.argv) > 1 else \
    '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3f'
r3 = {}
for line in open(MAP):
    if line.startswith('#'):
        continue
    p = line.rstrip('\n').split('\t') if '\t' in line else line.split()
    r3[int(p[0], 16)] = (int(p[2]), p[1], p[3] if len(p) > 3 else '')
cov = set()
if os.environ.get('LANE_JSON'):
    cov = {int(k, 16) for k in json.load(open(os.environ['LANE_JSON']))['covered']}
for t in lane.lane_tus():
    fns = t['fns']
    if not fns:
        continue
    have = {f['addr'] for f in fns}
    # the static initializer sits apart in .text.startup: check each contiguous run on its own
    runs = []
    for f in sorted(fns, key=lambda f: f['addr']):
        if runs and f['addr'] - runs[-1][1] < 0x400:
            runs[-1][1] = max(runs[-1][1], f['addr'] + f['size'])
        else:
            runs.append([f['addr'], f['addr'] + f['size']])
    lo, hi = runs[-1]
    extra = sorted(a for a in r3 if any(l <= a < h for l, h in runs) and a not in have)
    gone = [f for f in fns if f['addr'] not in r3]
    miss = [f for f in fns if cov and f['addr'] not in cov]
    if not (extra or gone or miss):
        continue
    print(f"== {t['link']} {t['path']} [{lo:#x},{hi:#x})")
    for a in extra:
        s, n, c = r3[a]
        print(f"  r3-only {a:#x} {s:6} {c:6} {n}")
    for f in gone:
        print(f"  lane-only {f['addr']:#x} {f['size']:6} {f['name'] or ''}")
    for f in miss:
        s, n, c = r3.get(f['addr'], (f['size'], '?', ''))
        print(f"  open {f['addr']:#x} {f['size']:6} {c:6} {n}")
