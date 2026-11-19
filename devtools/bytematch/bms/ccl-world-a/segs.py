#!/usr/bin/env python3
"""Compare two normalized listings (dumpfn.py's <prefix>.ours / <prefix>.retail) segment by segment,
cutting at every call: prints each segment's instruction count and closing call, ours | retail,
aligned on the call sequence with difflib. Large count differences point at the extra code.

usage: segs.py <prefix>
"""
import difflib, sys


def segs(path):
    out, n = [], 0
    for line in open(path):
        n += 1
        if line.startswith('call'):
            out.append((line.strip(), n))
            n = 0
    out.append(('<end>', n))
    return out


p = sys.argv[1]
a, b = segs(p + '.ours'), segs(p + '.retail')
sm = difflib.SequenceMatcher(None, [x[0] for x in a], [x[0] for x in b], autojunk=False)
for op, i1, i2, j1, j2 in sm.get_opcodes():
    for k in range(max(i2 - i1, j2 - j1)):
        l = a[i1 + k] if i1 + k < i2 else ('', '')
        r = b[j1 + k] if j1 + k < j2 else ('', '')
        mark = ' ' if op == 'equal' and l[1] == r[1] else '*'
        print(f'{mark} {i1 + k:4d} {str(l[1]):>4} {l[0][:40]:40} | {str(r[1]):>4} {r[0][:40]}')
