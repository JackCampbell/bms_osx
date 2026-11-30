#!/usr/bin/env python3
"""passseq.py <metal-gpu-intervals.xml> [frame index] [process, e.g. "bms_osx (1234)"]: the fragment passes and blits of
one rendered frame (from one G-buffer clear to the next) in GPU order, with their GPU ms and labels (-mtl_pass_labels)."""
import os
import re
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gputable import rows
ev = []
for r in rows(sys.argv[1]):
    if (sys.argv[3] if len(sys.argv) > 3 else 'bms_osx') not in r['_fmt'].get('process', ''): continue
    if r['_fmt'].get('event-depth', '0') not in ('0', ''): continue
    label = re.sub(r'\s*\(\s*bms_osx.*$', '', r['_fmt']['event-label']).strip()
    ev.append((int(r['start']), int(r['duration']) / 1e6, r['_fmt']['channel-name'], label))
ev.sort()
# frames start at the G-buffer clear
starts = [i for i, e in enumerate(ev) if re.search(r'_rt_gbdepthrt .*zclear', e[3]) and e[2] == 'Fragment']
k = int(sys.argv[2]) if len(sys.argv) > 2 else len(starts) // 2
a, b = starts[k], starts[k + 1]
seen = set()
for e in ev[a:b]:
    if e[2] != 'Fragment' and 'Blit' not in e[3]: continue
    print('%7.3f %-9s %s' % (e[1], e[2], e[3][:150]))
