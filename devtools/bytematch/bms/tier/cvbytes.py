#!/usr/bin/env python3
"""Functions whose code bytes differ between cvvar.sh variants and base (relocation fields included).

usage: cvbytes.py <matcher linux dir> <outdir>...
"""
import os
import sys

sys.path.insert(0, sys.argv[1])
from fnmatch_named import obj_functions  # noqa: E402

for outdir in sys.argv[2:]:
    bd = os.path.join(outdir, 'base')
    for v in sorted(os.listdir(outdir)):
        vd = os.path.join(outdir, v)
        if v == 'base' or not os.path.isdir(vd):
            continue
        tot, diff = 0, []
        for o in sorted(f for f in os.listdir(vd) if f.endswith('.o')):
            if not os.path.exists(os.path.join(bd, o)):
                continue
            a = {f['name']: f['code'] for f in obj_functions(os.path.join(bd, o))}
            b = {f['name']: f['code'] for f in obj_functions(os.path.join(vd, o))}
            tot += len(a)
            diff += [f'{o}:{n}' for n in a if a[n] != b.get(n)] + [f'{o}:{n} (new)' for n in b if n not in a]
        print(f'{os.path.basename(outdir)} {v}: {len(diff)} of {tot} functions differ')
        for d in diff[:40]:
            print('   ', d)
