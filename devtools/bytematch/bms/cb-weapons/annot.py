#!/usr/bin/env python3
"""Annotate a Ghidra decompile of a method with member names from layout.py output.

usage: annot.py <layout.txt> <decompile.c> <0xfuncaddr> [param]
`param[X]` and `param + X` are int-pointer offsets (4X bytes), `(int)param + X` byte offsets.
"""
import re, sys

L = []
for l in open(sys.argv[1]):
    o, s, n = l.split(None, 2)
    L.append((int(o, 16), int(s), n.strip().split('::')[-1]))


def name(off):
    hit = [r for r in L if r[0] <= off < r[0] + max(r[1], 1)]
    if not hit:
        return '?'
    o, s, n = hit[-1]
    return n + ('' if off == o else '+%#x' % (off - o))


P = sys.argv[4] if len(sys.argv) > 4 else 'param_1'
parts = re.split(r'(?m)^// ==== ', open(sys.argv[2]).read())
body = next(p for p in parts if p.startswith(sys.argv[3]))
num = r'(0x[0-9a-f]+|\d+)'
for line in body.splitlines():
    line = re.sub(r'\(int\)%s \+ %s\)?' % (P, num), lambda m: m.group(0) + '/*%s*/' % name(int(m.group(1), 0)), line)
    line = re.sub(r'(?<!\(int\))\b%s \+ %s' % (P, num), lambda m: m.group(0) + '/*%s*/' % name(4 * int(m.group(1), 0)), line)
    line = re.sub(r'\b%s\[%s\]' % (P, num), lambda m: m.group(0) + '/*%s*/' % name(4 * int(m.group(1), 0)), line)
    print(line)
