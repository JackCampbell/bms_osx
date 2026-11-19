#!/usr/bin/env python3
"""Number the virtual functions of an interface as declared in a header (GCC order: bases first,
then declaration order; overrides of a base's method keep the base's slot).

usage: vtslots.py <header> <class> [--base-slots N] [slot ...]
Single inheritance only; pass --base-slots for a base declared in another header. The class's
preprocessor conditionals are not evaluated, so check #ifdef'd methods by hand.
"""
import sys, re, argparse

ap = argparse.ArgumentParser()
ap.add_argument('header')
ap.add_argument('cls')
ap.add_argument('--base-slots', type=int, default=0)
ap.add_argument('slots', nargs='*', type=int)
a = ap.parse_intermixed_args()

src = open(a.header, encoding='latin-1').read()
src = re.sub(r'//[^\n]*', '', src)
src = re.sub(r'/\*.*?\*/', '', src, flags=re.S)
m = re.search(r'\b(?:class|struct|abstract_class)\s+(?:\w+\s+)?' + re.escape(a.cls) + r'\b[^;{]*\{', src)
if not m:
    sys.exit('class not found')
i, depth = m.end(), 1
while depth:
    c = src[i]
    depth += (c == '{') - (c == '}')
    i += 1
body = src[m.end():i - 1]
# collapse to top-level statements of the class body
stmts, cur, d = [], '', 0
for c in body:
    if c == '{':
        d += 1
        if d == 1:
            stmts.append(cur)
            cur = ''
        continue
    if c == '}':
        d -= 1
        continue
    if d:
        continue
    if c == ';':
        stmts.append(cur)
        cur = ''
    else:
        cur += c
stmts.append(cur)
n = a.base_slots
out = []
for s in stmts:
    s = ' '.join(s.split())
    if re.search(r'\bvirtual\b', s):
        if '~' in s:
            out.append((n, s)); n += 1
            out.append((n, s + ' [deleting]')); n += 1
        else:
            out.append((n, s)); n += 1
for slot, s in out:
    if not a.slots or slot in a.slots:
        print('%4d  %s' % (slot, s[:160]))
