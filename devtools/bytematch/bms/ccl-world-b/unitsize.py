#!/usr/bin/env python3
# unitsize.py <dump.inline> [N]: per-function self sizes at the start of small-function inlining
# (last "Inline summary" of each cgraph node before "Deciding on inlining of small functions"), biggest first
import re, sys
L = open(sys.argv[1], errors='replace').read().split('\n')
stop = next(i for i, l in enumerate(L) if l.startswith('Deciding on inlining of small functions'))
print(L[stop])
last = {}
name = None
for i in range(stop):
    m = re.match(r'Inline summary for (.*)/(\d+)( inlinable)?', L[i])
    if m:
        name = (m.group(1), m.group(2)); continue
    s = re.match(r'\s+self size:\s+(\d+)', L[i])
    if s and name:
        last[name[1]] = (int(s.group(1)), name[0]); name = None
tot = sum(v[0] for v in last.values())
print('nodes', len(last), 'sum', tot)
for sz, n in sorted(last.values(), reverse=True)[:int(sys.argv[2]) if len(sys.argv) > 2 else 40]:
    print('%6d  %s' % (sz, n[:150]))
