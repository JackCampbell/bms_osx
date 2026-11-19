#!/usr/bin/env python3
"""Strict check of one object function against a retail client address.
usage: at.py <obj.o> <symbol-regex> <0xaddr> [...]   (pairs of regex and address)"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lane  # noqa: E402
fnm = lane.fnm
R = fnm.load_retail(lane.RETAIL, maps=[lane.MAP], targets=True)
fns = fnm.obj_functions(sys.argv[1], refs=True)
args = sys.argv[2:]
for rx, ad in zip(args[::2], args[1::2]):
    addr = int(ad, 16)
    size = next(s for a, s in R['conf'] if a == addr) if any(a == addr for a, s in R['conf']) else None
    for fn in (f for f in fns if re.search(rx, f['name'])):
        n = size or fn['size']
        rb = fnm.retail_bytes(R, addr, n)
        loose = n == fn['size'] and fnm.masked_eq(rb, fn['code'], fn['mask'])
        strict = loose and fnm.strict_exact(R, fn, addr, rb)
        why = '' if strict or not loose else ' ' + str(fnm.target_misses(R, fn, addr, rb)[0] or fnm.literal_misses(R, fn, rb))
        print(f"{fn['name']} ours={fn['size']} retail={n} @{addr:#x} {'STRICT' if strict else 'LOOSE' if loose else 'DIFF'}{why}")
