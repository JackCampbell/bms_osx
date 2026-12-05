#!/usr/bin/env python3
"""Lane bms-r13-loadtime: how much of a traced load (iotrace.py --lines) a derived list (derive.py --out) covers.
usage: coverage.py <lines.tsv> <derive.tsv>"""
import collections, sys
from pathlib import Path
lines = [l.rstrip('\n').split('\t') for l in open(sys.argv[1])]
have = set()
for r in open(sys.argv[2]):
    b, arc, off, ln, name = r.rstrip('\n').split('\t')
    off, ln = int(off), int(ln)
    for k in range(off >> 20, ((off + max(ln, 1) - 1) >> 20) + 1):
        have.add((Path(b).name, int(arc), k))
tot = collections.Counter(); hit = collections.Counter(); ms_t = collections.Counter(); ms_h = collections.Counter()
missed = collections.Counter()
seen = set()
for store, arc, line, ms, th, who in lines:
    if th != 'M':
        continue
    key = (Path(store).name, int(arc), int(line) >> 20)
    ext = who.rsplit('.', 1)[-1]
    tot[ext] += 1; ms_t[ext] += float(ms)
    if key in have:
        hit[ext] += 1; ms_h[ext] += float(ms)
    else:
        missed[who] += float(ms)
T, H = sum(tot.values()), sum(hit.values())
print('main-thread lines covered: %d of %d (%.0f%%); time covered %.1f of %.1f s' % (H, T, 100.0 * H / max(1, T), sum(ms_h.values()) / 1000, sum(ms_t.values()) / 1000))
for k in sorted(tot, key=lambda k: -ms_t[k]):
    print('  %-6s %4d/%4d lines  %5.1f/%5.1f s' % (k, hit[k], tot[k], ms_h[k] / 1000, ms_t[k] / 1000))
print('derived lines never read on the main thread: %d' % len(have - {(Path(s).name, int(a), int(l) >> 20) for s, a, l, *_ in lines}))
print('top missed:')
for k, v in missed.most_common(25):
    print('  %6.0f ms %s' % (v, k))
