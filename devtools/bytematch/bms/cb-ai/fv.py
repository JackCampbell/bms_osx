#!/usr/bin/env python3
"""Compile variants of one function definition: fv.py <tu> <fn-regex> <variants-file>

The variants file holds complete replacement definitions separated by lines '//----'. Each
replaces the definition in the TU whose first line starts with the first line of the variant
(e.g. 'float CAI_BaseMarine::GetReactionDelay( CBaseEntity *pEnemy )'), up to the next '}' in
column 0. Copies go to /tmp and are compiled with `cb.py variants`.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))

tu, rx, vfile = sys.argv[1:4]
apply = int(sys.argv[4]) if len(sys.argv) > 4 else None   # fv.py ... N writes variant N into the TU
src = open(os.path.join(TREE, tu)).read()
variants = [v.strip('\n') + '\n' for v in open(vfile).read().split('//----\n') if v.strip()]


def substitute(text, v, i):
    head = v.split('\n', 1)[0].strip()
    a = text.find('\n' + head)
    if a < 0:
        sys.exit(f'variant {i}: no definition starting with {head!r}')
    a += 1
    b = text.index('\n}\n', a) + 3
    return text[:a] + v + text[b:]


if apply is not None:
    open(os.path.join(TREE, tu), 'w').write(substitute(src, variants[apply], apply))
    sys.exit(0)
paths = []
for i, v in enumerate(variants):
    out = substitute(src, v, i)
    p = f'/tmp/fv_{os.getpid()}_{i}.cpp'
    open(p, 'w').write(out)
    paths.append(p)
subprocess.call([sys.executable, os.path.join(HERE, 'cb.py'), 'variants', tu, rx] + paths)
for p in paths:
    os.remove(p)
