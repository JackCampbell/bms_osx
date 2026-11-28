#!/usr/bin/env python3
"""Diff the descriptor properties (MTLSPY_PROPS) of a warmed run's cold pipeline builds after the map request
against the warming run's builds of the same functions. usage: propdiff.py <warm log> <measured log>"""
import re, sys, collections
rps = re.compile(r'^\s*(\d+\.\d+) MTLSPY rps t=\S+ ms=(\S+) tid=\d+ thread=(\S+) .*?vs=(\S+) fs=(\S+)')
props = re.compile(r'MTLSPY props t=\S+ vs=(\S+) fs=(\S+) (.*)')
mark = re.compile(r'^\s*(\d+\.\d+) R9_MAP_REQUEST')
def parse(text):
    out = {}
    for x in re.split(r' (?=[A-Za-z0-9_.]+=)', ' ' + text):
        if '=' in x:
            a, v = x.split('=', 1); out[a.strip()] = v
    return out
def load(p):
    out, pend, mapt = [], {}, None
    for l in open(p, errors='replace'):
        if (m := mark.match(l)) and mapt is None: mapt = float(m[1])
        if (m := rps.match(l)): pend[(m[4], m[5])] = (float(m[1]), float(m[2]), m[3])
        elif (m := props.search(l)):
            k = (m[1], m[2]); t, ms, th = pend.pop(k, (0, 0, ''))
            out.append(dict(t=t, ms=ms, th=th, k=k, p=parse(m[3])))
    return out, mapt
warm, _ = load(sys.argv[1]); meas, mapt = load(sys.argv[2])
byk = collections.defaultdict(list)
for b in warm: byk[b['k']].append(b['p'])
diff = collections.Counter(); vals = collections.defaultdict(collections.Counter); n = nomatch = 0
for b in meas:
    if b['t'] < mapt or b['ms'] < 5: continue
    n += 1
    if b['k'] not in byk: nomatch += 1; continue
    best = min(byk[b['k']], key=lambda p: sum(p.get(a) != v for a, v in b['p'].items()))
    d = tuple(sorted(a for a in b['p'] if b['p'][a] != best.get(a)))
    diff[d] += 1
    for a in d: vals[a][(best.get(a), b['p'][a])] += 1
print('cold builds after the map request', n, '; functions never built while warming', nomatch)
for d, c in diff.most_common(10): print(' ', c, d)
for a, v in vals.items(): print('  values warm->real', a, v.most_common(6))
