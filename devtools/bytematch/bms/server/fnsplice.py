#!/usr/bin/env python3
"""Replace whole function definitions in one of our files with another tree's text, one TU at a time.
usage: fnsplice.py OURS.cpp OTHER.cpp CLASS FUNC [FUNC ...]
  Splices each CLASS::FUNC definition from OTHER.cpp (CR stripped) over ours, in place.
  Use git to revert; measure with retu.sh. A definition runs from its signature line (column 0)
  to the first following line that is exactly "}"."""
import re, sys

ours_p, other_p, cls = sys.argv[1:4]
funcs = sys.argv[4:]
ours = open(ours_p, encoding='latin-1').read()
other = open(other_p, encoding='latin-1').read().replace('\r', '')


def span(src, fn):
    m = re.search(r'^[A-Za-z][^\n;]*\b' + re.escape(cls) + '::' + re.escape(fn) + r'\s*\(', src, re.M)
    if not m:
        return None
    j = src.find('\n}', m.start())
    return (m.start(), j + 2) if j >= 0 else None


for fn in funcs:
    a, b = span(ours, fn), span(other, fn)
    if not a or not b:
        print(f'skip {fn}: ours={bool(a)} other={bool(b)}')
        continue
    ours = ours[:a[0]] + other[b[0]:b[1]] + ours[a[1]:]
    print(f'spliced {fn}')
open(ours_p, 'w', encoding='latin-1').write(ours)
