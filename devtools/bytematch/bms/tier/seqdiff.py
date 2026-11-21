#!/usr/bin/env python3
"""Aligned diff of an fndiff.py side-by-side dump with branch targets, call targets and stack
offsets normalised, so only real instruction differences show (grouped as hunks).
usage: seqdiff.py <fndiff output> [--loose]   (--loose also ignores registers)
"""
import difflib
import re
import sys

loose = '--loose' in sys.argv
ours, ret = [], []
for line in open(sys.argv[1]):
    if '|' not in line or line.startswith('=='):
        continue
    a, b = line[2:].split('|', 1)
    for side, txt in ((ours, a.strip()), (ret, b.strip())):
        if txt:
            side.append(txt)


def norm(s):
    s = re.sub(r'^(j\w+|call) 0x[0-9a-f]+', r'\1 X', s)
    s = re.sub(r'(ebx [+-] )0x[0-9a-f]+', r'\1G', s)
    if loose:
        s = re.sub(r'\be[a-ds][xip]\b|\be[sd]i\b', 'R', s)
        s = re.sub(r'ebp - 0x[0-9a-f]+', 'ebp-S', s)
    return s


no, nr = [norm(x) for x in ours], [norm(x) for x in ret]
sm = difflib.SequenceMatcher(None, no, nr, autojunk=False)
eq = 0
for op, i1, i2, j1, j2 in sm.get_opcodes():
    if op == 'equal':
        eq += i2 - i1
        continue
    print('@@ ours %d-%d  retail %d-%d (%s)' % (i1, i2, j1, j2, op))
    for k in range(i1, i2):
        print('  - %s' % ours[k])
    for k in range(j1, j2):
        print('  + %s' % ret[k])
print('# equal %d / ours %d / retail %d' % (eq, len(ours), len(ret)))
