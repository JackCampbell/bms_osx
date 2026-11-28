#!/usr/bin/env python3
"""Classify the cold Metal pipeline builds (ms >= --cold) of a menu_probe.py run by phase:
'program' = the (vs, fs) AIR functions were never in an earlier pipeline; 'fs-only'/'vs-only' = one stage new;
'variant' = the same functions were built before with another descriptor (blend, formats, mask, vd).
For variants, prints which descriptor fields differ from the closest earlier build."""
import re, sys, collections
from pathlib import Path
wall = re.compile(r'^\s*(\d+\.\d+)\s+(.*)')
rps = re.compile(r'MTLSPY rps t=(\S+) ms=(\S+) tid=\d+ thread=(\S+) (?:ok|hit)=\d+ (?:opts=\S+ |plain )?vs=(\S+) fs=(\S+) (.*)')
cold = 5.0
for arg in sys.argv[1:]:
    rows = [(float(m[1]), m[2]) for l in Path(arg).read_text(errors='replace').splitlines() if (m := wall.match(l))]
    marks = {}
    for t, e in rows:
        for k in ('R9_MENU_BEGIN', 'R9_MAP_REQUEST', 'R9_WALK_START', 'R9_WALK_END'):
            if k in e and not e.lstrip().startswith('alias') and k not in marks:
                marks[k] = t
    def phase(t):
        if 'R9_WALK_START' in marks and marks['R9_WALK_START'] <= t <= marks.get('R9_WALK_END', 1e9): return 'walk'
        if 'R9_MAP_REQUEST' in marks and t >= marks['R9_MAP_REQUEST']: return 'map'
        if 'R9_MENU_BEGIN' in marks and t >= marks['R9_MENU_BEGIN']: return 'menu'
        return 'startup'
    seen_pair, seen_vs, seen_fs = {}, set(), set()
    stats = collections.defaultdict(lambda: collections.Counter())
    ms_by = collections.defaultdict(lambda: collections.Counter())
    diffs = collections.Counter()
    for t, e in rows:
        m = rps.search(e)
        if not m: continue
        ms, thread, vs, fs, desc = float(m[2]), m[3], m[4], m[5], m[6]
        desc = re.sub(r' archives=\d+', '', desc)
        fields = dict(f.split('=', 1) for f in desc.split())
        ph = phase(t)
        if ms >= cold:
            if (vs, fs) in seen_pair:
                kind = 'variant'
                best = min(seen_pair[(vs, fs)], key=lambda o: sum(o.get(k) != v for k, v in fields.items()))
                d = tuple(sorted(k for k in set(fields) | set(best) if fields.get(k) != best.get(k)))
                if ph in ('walk', 'map'): diffs[(ph, d)] += 1
            elif vs in seen_vs and fs in seen_fs: kind = 'both-stages-seen'
            elif fs in seen_fs: kind = 'vs-new'
            elif vs in seen_vs: kind = 'fs-new'
            else: kind = 'program'
            who = 'worker' if 'preload' in thread else 'game'
            stats[ph][(kind, who)] += 1; ms_by[ph][(kind, who)] += ms
        seen_pair.setdefault((vs, fs), []).append(fields); seen_vs.add(vs); seen_fs.add(fs)
    print(arg)
    for ph in ('startup', 'menu', 'map', 'walk'):
        print(' ', ph, ', '.join('%s/%s %d (%.0f ms)' % (k[0], k[1], n, ms_by[ph][k]) for k, n in sorted(stats[ph].items())))
    for (ph, d), n in diffs.most_common(12):
        print('   variant field diff', ph, d, n)
