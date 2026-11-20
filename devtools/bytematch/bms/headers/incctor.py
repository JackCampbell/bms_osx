#!/usr/bin/env python3
"""Give fxctmp9 index constructors CS:GO fxc_prep.pl's arguments:
  X_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
  X_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
Only the constructor declarator line changes. usage: incctor.py <in dir> <out dir>"""
import os, re, sys, glob
src, dst = sys.argv[1], sys.argv[2]
os.makedirs(dst, exist_ok=True)
rx = re.compile(r'^(\t)(\w+)_(Static|Dynamic)_Index\(\s*\)\s*$', re.M)
args = {'Static': 'IShaderShadow *pShaderShadow, IMaterialVar **params', 'Dynamic': 'IShaderDynamicAPI *pShaderAPI'}
n = bad = 0
for p in sorted(glob.glob(os.path.join(src, '*.inc'))):
    t = open(p, newline='', encoding='latin-1').read()
    t2, k = rx.subn(lambda m: f'{m.group(1)}{m.group(2)}_{m.group(3)}_Index( {args[m.group(3)]} )', t)
    if k != 2:
        bad += 1
        print(f'{os.path.basename(p)}: {k} constructors')
    n += k
    open(os.path.join(dst, os.path.basename(p)), 'w', newline='', encoding='latin-1').write(t2)
print(f'{n} constructors rewritten, {bad} files without exactly 2', file=sys.stderr)
