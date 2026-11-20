#!/usr/bin/env python3
"""Unwritten functions and likely stubs of the lane, by retail bytes still open.

usage: stubs.py <tumatch.json> [RATIO]

Reads `tumatch.py --json` output. Lists every retail function that has no compiled
counterpart ('missing') and every non-exact one whose compiled body is smaller than
RATIO (default 0.5) of retail's, largest open byte count first (after ccl-hud's stubs.py).
"""
import json, re, subprocess, sys

ratio = float(sys.argv[2]) if len(sys.argv) > 2 else 0.5
d = json.load(open(sys.argv[1]))
rows = []
for tu, v in d['tus'].items():
    for f in v['funcs']:
        st, size = f['status'], f['size']
        if st == 'exact':
            continue
        m = re.match(r'size([+-]\d+) ', st)
        ours = 0 if st == 'missing' else size + (int(m.group(1)) if m else 0)
        if ours < size * ratio:
            rows.append((size - ours, tu.rsplit('/', 1)[1], ours, size, f['name']))
names = subprocess.run(['c++filt'], input='\n'.join(r[4] for r in rows), capture_output=True,
                       text=True).stdout.splitlines() if rows else []
tot = 0
for (gap, tu, ours, size, _), dem in sorted(zip(rows, names), reverse=True):
    tot += gap
    print(f'{gap:6} {tu:32.32} ours {ours:5} retail {size:5}  {dem[:90]}')
print(f'{len(rows)} functions, {tot} retail bytes open')
