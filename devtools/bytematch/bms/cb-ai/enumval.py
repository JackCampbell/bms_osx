#!/usr/bin/env python3
"""Values of a sequential C enum in a header: enumval.py HEADER FIRST_NAME [value-or-name ...]

Counts from FIRST_NAME (value 0 unless it has '= N'); prints NAME=VALUE for the requested
values (hex or decimal) or names, or the whole enum without arguments.
"""
import re
import sys

hdr, first, want = sys.argv[1], sys.argv[2], sys.argv[3:]
src = re.sub(r'//[^\n]*|/\*.*?\*/', '', open(hdr).read(), flags=re.S)
src = src[src.index(first):]
src = src[:src.index('}')]
vals, v = {}, -1
for item in src.split(','):
    item = item.strip()
    if not item or item.startswith('#'):
        continue
    m = re.match(r'(\w+)\s*(?:=\s*(.+))?$', item, re.S)
    if not m:
        continue
    name, expr = m.groups()
    v = int(eval(expr, {}, vals)) if expr else v + 1
    vals[name] = v
rev = {}
for k, x in vals.items():
    rev.setdefault(x, k)
for w in want or [str(x) for x in sorted(rev)]:
    if w in vals:
        print(f'{w}={vals[w]:#x}')
    else:
        x = int(w, 0)
        print(f'{x:#x}={rev.get(x)}')
