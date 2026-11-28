#!/usr/bin/env python3
"""Cache misses of a run on a warmed cache, against everything the warming run built.
usage: misses.py <warming stdout.log> <measured stdout.log> [--cold MS]"""
import re, sys, collections
from pathlib import Path
rps = re.compile(r'^\s*(\d+\.\d+) MTLSPY rps t=\S+ ms=(\S+) tid=\d+ thread=(\S+) (?:ok|hit)=\d+ (?:opts=\S+ |plain )?vs=(\S+) fs=(\S+) (.*)')
mark = re.compile(r'^\s*(\d+\.\d+) (R9_MAP_REQUEST|R9_WALK_START|R9_WALK_END)')
cold = float(sys.argv[3]) if len(sys.argv) > 3 else 5.0
def builds(p):
    out, marks = [], {}
    for l in Path(p).read_text(errors='replace').splitlines():
        if (m := mark.match(l)): marks.setdefault(m[2], float(m[1]))
        if (m := rps.match(l)):
            out.append(dict(t=float(m[1]), ms=float(m[2]), th=m[3], vs=m[4], fs=m[5], d=re.sub(r' archives=\d+', '', m[6])))
    return out, marks
warm, _ = builds(sys.argv[1])
meas, marks = builds(sys.argv[2])
wpair = collections.defaultdict(list); wvs = set(); wfs = set()
for b in warm:
    wpair[(b['vs'], b['fs'])].append(b['d']); wvs.add(b['vs']); wfs.add(b['fs'])
ms = sorted(b['ms'] for b in meas if b['t'] >= marks.get('R9_MAP_REQUEST', 0))
print('builds after the map request: %d; ms percentiles 50/90/99: %.2f %.2f %.2f' % (len(ms), ms[len(ms)//2], ms[int(len(ms)*.9)], ms[int(len(ms)*.99)]))
kinds = collections.Counter(); fields = collections.Counter()
for b in meas:
    if b['t'] < marks.get('R9_MAP_REQUEST', 1e9) or b['ms'] < cold: continue
    ph = 'walk' if marks.get('R9_WALK_START', 1e9) <= b['t'] <= marks.get('R9_WALK_END', 0) else 'map'
    k = (b['vs'], b['fs'])
    if k in wpair:
        kind = 'same functions, other descriptor' if b['d'] not in wpair[k] else 'same functions and descriptor'
        f = dict(x.split('=', 1) for x in b['d'].split())
        best = min(wpair[k], key=lambda d: sum(f.get(a) != v for a, v in (x.split('=', 1) for x in d.split())))
        bf = dict(x.split('=', 1) for x in best.split())
        fields[tuple(sorted(a for a in f if f[a] != bf.get(a)))] += 1
    elif b['vs'] in wvs and b['fs'] in wfs: kind = 'both stages warmed, not together'
    elif b['fs'] in wfs: kind = 'new vertex function'
    elif b['vs'] in wvs: kind = 'new fragment function'
    else: kind = 'both functions new'
    kinds[(ph, kind)] += 1
for k, v in sorted(kinds.items()): print(' ', k, v)
for k, v in fields.most_common(10): print('   descriptor fields differing', k, v)
