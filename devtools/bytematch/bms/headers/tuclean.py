#!/usr/bin/env python3
"""Per object: how many functions match retail including branch sizes (jscan.py normalisation).

usage: tuclean.py <retail.so[=map]> <obj.o> ...
Prints `<same> <total> <.text bytes> <object>` per object, fully matching objects first, so
hostas.sh samples can favour TUs where any assembler difference is decisive.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from jscan import load, compare  # noqa: E402

retail = load(sys.argv[1])
rows = []
for o in sys.argv[2:]:
    funcs = load(o)
    if not funcs:
        continue
    same = sum(1 for n, b in funcs.items() if n in retail and compare(retail[n], b)[0] == 'same')
    rows.append((same == len(funcs), same, len(funcs), sum(len(b) for b in funcs.values()), o))
for full, same, n, size, o in sorted(rows, key=lambda r: (not r[0], -r[3])):
    print(same, n, size, os.path.basename(o)[:-2])
