#!/usr/bin/env python3
"""Integration 36 smoke checks on one skyflash.py run: map, archive, hitch lines, routine tometal lines (stdout vs console).
usage: smokecheck.py <run dir>"""
import re, sys
from pathlib import Path
run = Path(sys.argv[1])
con = (run / 'console.log').read_text(errors='replace')
out = (run / 'stdout.log').read_text(errors='replace')
ROUTINE = r'\[tometal\] (pipeline \(background\)|pipeline left out of archive|pipeline list saved|pipeline archive [0-9a-f]{2} rebuilt)'
def count(pat, text): return len(re.findall(pat, text, re.M))
maps = re.findall(r'^(?:Map|map):? *(bm_\w+)|Loading map "?(bm_\w+)', con, re.M)
print('maps:', sorted({a or b for a, b in maps}) or re.findall(r'bm_c\w+', con)[:3])
for label, pat in [('left out of archive', r'pipeline left out of archive'), ('shard rebuilt', r'pipeline archive [0-9a-f]{2} rebuilt'),
                   ('rebuild failed too', r'rebuilt .*that failed too'), ('background builds', r'pipeline \(background\)'),
                   ('list saved', r'pipeline list saved'), ('shards opened ahead', r'shards opened ahead'),
                   ('staging dirs removed', r'removed \d+ staging directories')]:
    print('%-22s stdout %4d  console %4d' % (label, count(pat, out), count(pat, con)))
print('routine tometal lines in console:', count(ROUTINE, con))
both = con + out
mh = re.findall(r'\[tometal\] hitch .*', con)
fh = re.findall(r'\[frame\] hitch .*', con)
print('tometal hitch lines %d, with the new breakdown (render thread / waits / GPU / archive lookups): %d' % (
    len(mh), sum(1 for l in mh if 'render thread worked' in l and 'archive lookups' in l and 'GPU' in l)))
print('[frame] hitch lines (host_hitch_ms):', len(fh))
for l in (mh[:1] + fh[:1]):
    print('  e.g.', l[:400])
for l in re.findall(r'^.*\[tometal\] (?:session|pipeline archive:|removed \d+ staging).*$', both, re.M)[:8]:
    print('  ', l[:300])
print('nofocus suppressed:', count(r'\[nofocus\] suppressed', both))
