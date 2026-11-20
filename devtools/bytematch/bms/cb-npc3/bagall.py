#!/usr/bin/env python3
"""bag.py for every non-exact function of an object: size, instruction counts and the layout-independent difference.

usage: bagall.py <obj.o> [symbol-regex]
Sorted by retail size. bag = sum of |count differences| of normalized instructions (0 = same operations, only block
order, registers or stack slots differ).
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bag import norm  # noqa: E402
from fdiff import Obj, retail_image, retail_lines  # noqa: E402


def main():
    o = Obj(sys.argv[1])
    rx = re.compile(sys.argv[2] if len(sys.argv) > 2 else '.')
    im = retail_image()
    clone = re.compile(r'\.(part|isra|constprop)\.\d+$')
    rows = []
    for name, shndx, start, size in o.funcs:
        if not rx.search(name):
            continue
        rname = name
        if rname not in im.names and clone.search(name):
            base = clone.sub(r'.\1.', name)
            rname = next((n for n in im.names if clone.sub(r'.\1.', n) == base), None)
        if rname not in im.names:
            continue
        addr, rsize = im.names[rname]
        ours = o.lines(shndx, start, size)
        ret = retail_lines(im, addr, rsize)
        if [k for _, _, k in ours] == [k for _, _, k in ret]:
            continue
        a = collections.Counter(filter(None, (norm(k, False) for _, _, k in ours)))
        b = collections.Counter(filter(None, (norm(k, False) for _, _, k in ret)))
        bag = sum(abs(a[k] - b[k]) for k in set(a) | set(b))
        rows.append((rsize, size, bag, sum(a.values()), sum(b.values()), name))
    for rsize, size, bag, na, nb, name in sorted(rows, reverse=True):
        print(f'{rsize:6d} {size:6d} bag={bag:4d} ins {na}/{nb}  {name}')


if __name__ == '__main__':
    main()
