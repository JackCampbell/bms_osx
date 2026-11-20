#!/usr/bin/env python3
"""Print a range of one function, ours or retail, with fdiff.py's symbolic operands.

usage: fr.py <obj.o> <symbol-regex> <from> <to> [--retail] [--raw]   (hex offsets from the function start;
--raw prints internal branch targets as function offsets instead of L)
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fdiff import Obj, retail_image, retail_lines  # noqa: E402


def main():
    raw = '--raw' in sys.argv
    args = [a for a in sys.argv[1:] if a not in ('--retail', '--raw')]
    obj, pat, lo, hi = args[0], args[1], int(args[2], 16), int(args[3], 16)
    o = Obj(obj)
    rx = re.compile(pat)
    name, shndx, start, size = next(f for f in o.funcs if rx.search(f[0]))
    if '--retail' in sys.argv:
        im = retail_image()
        addr, rsize = im.names[name]
        lines = retail_lines(im, addr, rsize)
    else:
        lines = o.lines(shndx, start, size)
    base = addr if '--retail' in sys.argv else start
    for off, txt, key in lines:
        if lo <= off < hi:
            if raw and key.endswith(' L'):
                key = re.sub(r'0x[0-9a-f]+', lambda m: '%x' % (int(m.group(0), 16) - base), txt)
            print('%5x  %s' % (off, key))


if __name__ == '__main__':
    main()
