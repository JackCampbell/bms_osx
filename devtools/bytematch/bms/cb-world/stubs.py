#!/usr/bin/env python3
"""List open lane functions whose compiled body is much smaller than retail's (hidden stubs).

usage: stubs.py tumatch.json [RATIO] [MINSIZE]
Reads `tumatch.py --json` output (miss rows carry our size as the sixth field). Prints every miss whose
compiled size is below RATIO (default 0.6) of retail's and whose retail size is at least MINSIZE (default 64),
largest byte gap first, plus the per-TU sum of the gaps.
"""
import collections
import json
import sys

ratio = float(sys.argv[2]) if len(sys.argv) > 2 else 0.6
minsize = int(sys.argv[3]) if len(sys.argv) > 3 else 64
rows = []
for tu in json.load(open(sys.argv[1])):
    for m in tu['miss']:
        ours = m[5] if len(m) > 5 else None
        if ours is None or m[1] < minsize or ours >= m[1] * ratio:
            continue
        rows.append((m[1] - ours, tu['file'].rsplit('/', 1)[1], m[0], ours, m[1], m[2], m[4]))
per = collections.Counter()
for r in sorted(rows, reverse=True):
    per[r[1]] += r[0]
    print(f'{r[0]:6} {r[1]:34} {r[2]:#x} ours {r[3]:5} retail {r[4]:5} {r[5]:20} {r[6][:90]}')
print()
for tu, gap in per.most_common():
    print(f'{gap:7} {tu}')
print(f'{sum(per.values()):7} total gap, {len(rows)} functions')
