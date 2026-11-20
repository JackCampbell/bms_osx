#!/usr/bin/env python3
"""Rewrite a draw's top-level dynamic block `if ( pShaderAPI ) { ... } pShader->Draw();` (or DYNAMIC_STATE)
into the early-return form retail's layout needs:

    if ( !pShaderAPI ) { pShader->Draw(); return; }
    { ... }
    pShader->Draw();

GCC's call heuristic then hits both arms of the test, so the dynamic block keeps the pointer/early-return
prediction (about 90%) and joins the no-regeneration path's trace; cross-jumping merges the two Draw tails.

usage: earlyret.py <in.cpp> <out.cpp> <line> [line ...]   (1-based lines of the `if ( pShaderAPI )`)
"""
import sys

src, dst, lines = sys.argv[1], sys.argv[2], sorted(map(int, sys.argv[3:]), reverse=True)
L = open(src).read().split('\n')
for n in lines:
    i = n - 1
    s = L[i].strip()
    assert s in ('if ( pShaderAPI )', 'DYNAMIC_STATE'), (n, L[i])
    assert L[i + 1].strip() == '{', (n + 1, L[i + 1])
    ind = L[i][:len(L[i]) - len(L[i].lstrip())]
    L[i:i + 1] = [f'{ind}if ( !pShaderAPI )', f'{ind}{{', f'{ind}\tpShader->Draw();', f'{ind}\treturn;', f'{ind}}}', '']
open(dst, 'w').write('\n'.join(L))
