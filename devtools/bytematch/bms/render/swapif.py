#!/usr/bin/env python3
"""Layout probe: swap the arms of `if ( COND ) { A } else { B }` into `if ( !COND ) { B } else { A }`
(GCC's bb-reorder breaks 50/50 ties by block order). Handles the `#ifndef _X360` / `#endif` wrappers
around the `if` and `else` lines, and inverts simple `<`/`>=`/`>`/`<=`/`==`/`!=` comparisons.

usage: swapif.py <in.cpp> <out.cpp> <line> [line ...]   (1-based lines of the `if`)
"""
import re, sys

INV = {'<': '>=', '>=': '<', '>': '<=', '<=': '>', '==': '!=', '!=': '=='}


def block(L, j):
    assert L[j].strip() == '{', (j + 1, L[j])
    d, k = 0, j
    while True:
        d += L[k].count('{') - L[k].count('}')
        if d == 0:
            return k
        k += 1


def swap(L, i):
    m = re.match(r'(\s*)if \( (.*) (<|>=|>|<=|==|!=) (.*) \)\s*$', L[i])
    assert m, (i + 1, L[i])
    cond = f'{m.group(1)}if ( {m.group(2)} {INV[m.group(3)]} {m.group(4)} )'
    pre = i - 1 if L[i - 1].strip() == '#ifndef _X360' else i
    j = i + 1
    if L[j].strip() == '#endif':
        j += 1
    k = block(L, j)
    a = L[j:k + 1]
    e = k + 1
    if L[e].strip() == '#ifndef _X360':
        e += 1
    assert L[e].strip() == 'else', (e + 1, L[e])
    b0 = e + 1
    b1 = block(L, b0)
    end = b1 + 1
    if end < len(L) and L[end].strip() == '#endif' and pre != i:
        end += 1
    ind = m.group(1)
    return L[:pre] + [cond] + L[b0:b1 + 1] + [ind + 'else'] + a + L[end:]


src, out, *lines = sys.argv[1:]
L = open(src).read().split('\n')
for ln in sorted(map(int, lines), reverse=True):
    L = swap(L, ln - 1)
open(out, 'w').write('\n'.join(L))
