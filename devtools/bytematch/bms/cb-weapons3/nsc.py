#!/usr/bin/env python3
"""Collapse inlined network-var change blocks in a dectu.sh decompile (prints to stdout).

usage: nsc.py <tu.c>
Each `if (<m_pPev/edict-flag byte> == '\\0') { ...GetChangeAccessor... } else { ... |= 1; store }` becomes
`/*NSC*/ store` (the store both branches end with). Widened copy of cb-npc3/nsc.py: also matches the
`(char)p[0x17]` and thunk (`p + -0x464`) forms.
"""
import re
import sys

L = open(sys.argv[1]).read().split('\n')
HEAD = re.compile(r"if \(\(?[^()]*\(?char\)?.*== '\\0'\) \{\s*$")


def block_end(j):
    d = 0
    while True:
        d += L[j].count('{') - L[j].count('}')
        j += 1
        if d == 0:
            return j


out = []
i = 0
while i < len(L):
    l = L[i]
    if HEAD.search(l):
        j = block_end(i)
        body = L[i:j]
        if any('GetChangeAccessor' in b for b in body):
            tail = ''
            if j < len(L) and L[j].strip().startswith('else'):
                k = block_end(j)
                els = [s.strip() for s in L[j + 1:k - 1] if s.strip()]
                if els and '| 1;' not in els[-1]:
                    tail = ' ' + els[-1]
                j = k
            out.append(l[:len(l) - len(l.lstrip())] + '/*NSC*/' + tail)
            i = j
            continue
    out.append(l)
    i += 1
print('\n'.join(out))
