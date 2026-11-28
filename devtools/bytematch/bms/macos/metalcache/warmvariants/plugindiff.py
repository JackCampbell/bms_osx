#!/usr/bin/env python3
"""Byte offsets where a missed pipeline's fragment pluginData differs from the warm-up build of the same
functions (closest one), with the warm/real byte values. usage: plugindiff.py <warm log> <measured log>"""
import re, sys, collections
rps = re.compile(r'^\s*(\d+\.\d+) MTLSPY rps t=\S+ ms=(\S+) tid=\d+ thread=(\S+) .*?vs=(\S+) fs=(\S+)')
props = re.compile(r'MTLSPY props t=\S+ vs=(\S+) fs=(\S+) .*?ff\.pluginData\.hex=([0-9a-f]*)')
mark = re.compile(r'^\s*(\d+\.\d+) R9_MAP_REQUEST')
def load(p):
    out, pend, mapt = [], {}, None
    for l in open(p, errors='replace'):
        if (m := mark.match(l)) and mapt is None: mapt = float(m[1])
        if (m := rps.match(l)): pend[(m[4], m[5])] = (float(m[1]), float(m[2]))
        elif (m := props.search(l)):
            k = (m[1], m[2]); t, ms = pend.pop(k, (0, 0))
            out.append(dict(t=t, ms=ms, k=k, b=bytes.fromhex(m[3])))
    return out, mapt
warm, _ = load(sys.argv[1]); meas, mapt = load(sys.argv[2])
byk = collections.defaultdict(list)
for b in warm: byk[b['k']].append(b['b'])
offs = collections.Counter(); vals = collections.defaultdict(collections.Counter); same = 0; n = 0
for b in meas:
    if b['t'] < mapt or b['ms'] < 5 or b['k'] not in byk: continue
    n += 1
    best = min(byk[b['k']], key=lambda w: sum(x != y for x, y in zip(w, b['b'])) + abs(len(w) - len(b['b'])))
    d = [i for i in range(max(len(best), len(b['b']))) if (best[i:i+1] != b['b'][i:i+1])]
    if not d: same += 1
    offs[tuple(d)] += 1
    for i in d: vals[i][(best[i:i+1].hex(), b['b'][i:i+1].hex())] += 1
print('misses with warm-up functions', n, '; identical pluginData', same)
for d, c in offs.most_common(8): print(' ', c, 'offsets', d)
for i in sorted(vals): print('  byte %3d warm->real' % i, vals[i].most_common(6))
