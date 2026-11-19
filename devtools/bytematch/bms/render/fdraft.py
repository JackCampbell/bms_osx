#!/usr/bin/env python3
"""Annotated call list (interface slots named) plus the macro sequence for any stdshader_dx9
function, e.g. the unnamed Crowbar G-buffer helpers. usage: fdraft.py 0xADDR [...]"""
import sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from rdis import Mod
from shaderdraft import annotate
from macros import events

M = Mod('stdshader_dx9')
for s in sys.argv[1:]:
    ad = int(s, 16)
    size = M.fde[ad]
    print(f'// {ad:#x} {size} {M.names.get(ad, "?")}')
    print('// macros:')
    for entry, at, kind, args in events(M, ad, size):
        print(f'//   {at:#x} {kind}( {", ".join(str(x) for x in args)} )')
    print('\n'.join(annotate(M, ad, size, free=not M.names.get(ad, '').startswith('_ZN'))))
