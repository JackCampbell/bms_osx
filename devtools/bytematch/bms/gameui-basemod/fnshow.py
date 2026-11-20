#!/usr/bin/env python3
"""Print split decompiles (fnindex.py --split) of a retail address range compactly: drops local
declarations, Ghidra warnings/try comments, stack-protector lines and blank lines.

usage: fnshow.py <lo> <hi> [--skip a,b,...] [--dir DIR]
"""
import argparse, os, re

ap = argparse.ArgumentParser()
ap.add_argument('lo')
ap.add_argument('hi')
ap.add_argument('--skip', default='')
ap.add_argument('--dir', default='/Volumes/Expansion/mac-ports/blackmesa-work/gameui-basemod/fn')
a = ap.parse_args()
lo, hi = int(a.lo, 16), int(a.hi, 16)
skip = {int(x, 16) for x in a.skip.split(',') if x}
decl = re.compile(r'^\s+(undefined\d?|int|uint|char|byte|bool|float|double|code|ushort|short|longlong|ulonglong|'
                  r'undefined\d?\s*\*+|\w+\s*\*+)\s+[\w\[\]\s\*,]+;\s*$')
for f in sorted(os.listdir(a.dir), key=lambda s: int(s[:-2], 16)):
    addr = int(f[:-2], 16)
    if not (lo <= addr < hi) or addr in skip:
        continue
    for line in open(os.path.join(a.dir, f)):
        s = line.rstrip()
        if not s.strip() or '/* WARNING' in s or '/* try {' in s or 'in_GS_OFFSET' in s or 'stack_chk_fail' in s:
            continue
        if decl.match(s) and '=' not in s and '(' not in s:
            continue
        print(s)
