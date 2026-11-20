#!/usr/bin/env python3
"""Aligned diff of one function: ours vs retail, using difflib on normalized instructions.

usage: fdalign.py <fd.sh 'all' output file> [context]
Reads the two columns of fd.sh/fndiff.py output, normalizes jump/call targets, GOT/ebx offsets and
rodata displacements, then prints a unified diff (ours '-', retail '+') so insertions and deletions
show up as such instead of shifting every following line.
"""
import difflib, re, sys

def norm(s):
    s = s.strip()
    s = re.sub(r'^(j\w+|call)\s+0x[0-9a-f]+', r'\1 X', s)
    s = re.sub(r'\[ebx [+-] 0x[0-9a-f]+\]', '[ebx+G]', s)
    s = re.sub(r'\[ebx\]', '[ebx+G]', s)
    s = re.sub(r'(lea \w+, )\[ebx [+-] 0x[0-9a-f]+\]', r'\1[ebx+G]', s)
    s = re.sub(r'(lea \w+, )\[ebx \+ 8\]', r'\1[ebx+G]', s)
    s = re.sub(r'add ebx, 0x[0-9a-f]+', 'add ebx, G', s)
    return s

ours, ret = [], []
for line in open(sys.argv[1]):
    if line.startswith('=='):
        continue
    body = line[2:]
    if '|' not in body:
        continue
    a, b = body.split('|', 1)
    if a.strip():
        ours.append(a.rstrip())
    if b.strip():
        ret.append(b.strip())
ctx = int(sys.argv[2]) if len(sys.argv) > 2 else 3
na, nb = [norm(x) for x in ours], [norm(x) for x in ret]
sm = difflib.SequenceMatcher(None, na, nb, autojunk=False)
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal':
        if i2 - i1 > 2 * ctx:
            for k in range(i1, i1 + ctx): print('  ', ours[k].strip())
            print('   ... %d equal (ours %d, retail %d)' % (i2 - i1 - 2 * ctx, i1 + ctx, j1 + ctx))
            for k in range(i2 - ctx, i2): print('  ', ours[k].strip())
        else:
            for k in range(i1, i2): print('  ', ours[k].strip())
        continue
    for k in range(i1, i2): print('- ', ours[k].strip())
    for k in range(j1, j2): print('+ ', ret[k])
print('ratio %.3f  ours %d insns, retail %d insns' % (sm.ratio(), len(ours), len(ret)))
