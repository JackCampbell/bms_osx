#!/usr/bin/env python3
"""autonest.py <src.cpp> <method> <out-variants.py>: variant set for xbgen.py/mrun.sh that splits each
'if ( A && B )' in <method> (single-line condition, no 'else' after its body) into 'if ( A )' / 'if ( B )'
on two lines. One variant per site (N1, N2, ...), plus ALL with every site split. Prints the site count."""
import re
import sys

src, method, out = sys.argv[1:4]
lines = open(src).read().split('\n')
if '::' in method:
    hrx, end = re.compile(r'^[\w:*& ]+?\b%s\(' % re.escape(method)), '}'
else:
    hrx, end = re.compile(r'^\t(virtual )?[\w:*& ]+?\b%s\(' % re.escape(method)), '\t}'
start = 0
if '/' in method:  # Class/Method: in-class definition inside 'class Class'
    cls, method = method.split('/')
    hrx = re.compile(r'^\t(virtual )?[\w:*& ]+?\b%s\(' % re.escape(method))
    start = next(k for k, l in enumerate(lines) if re.match(r'^class %s\b' % cls, l))
i = next(k for k in range(start, len(lines)) if hrx.match(lines[k]) and not lines[k].rstrip().endswith(';'))
j = next(k for k in range(i + 1, len(lines)) if lines[k] == end)
IF = re.compile(r'^(\s*)(else )?if \( (.*) \)\s*$')


def split_top(cond):
    depth = 0
    for k, ch in enumerate(cond):
        depth += ch in '(['
        depth -= ch in ')]'
        if depth == 0 and cond.startswith(' && ', k):
            return cond[:k], cond[k + 4:]
    return None


def body_end(k):
    """index of the last line of the if-body starting after line k"""
    ind = IF.match(lines[k]).group(1)
    n = k + 1
    if lines[n].strip() == '{':
        while not (lines[n] == ind + '}'):
            n += 1
        return n
    m = IF.match(lines[n])
    if m:
        return body_end(n)
    return n


sites = []
for k in range(i, j):
    m = IF.match(lines[k])
    if not m or m.group(2):
        continue
    parts = split_top(m.group(3))
    if not parts or '||' in m.group(3):
        continue
    if sum(l == lines[k] for l in lines[i:j + 1]) > 1:
        continue
    e = body_end(k)
    if lines[e + 1].strip().startswith('else'):
        continue
    ind = m.group(1)
    new = '%sif ( %s )\n%sif ( %s )' % (ind, parts[0], ind, parts[1])
    sites.append((lines[k], new))
with open(out, 'w') as f:
    f.write('VARIANTS = {\n    "0": [],\n')
    for n, (old, new) in enumerate(sites, 1):
        f.write('    "N%d": [(%r, %r)],\n' % (n, old + '\n', new + '\n'))
    if len(sites) > 1:
        f.write('    "ALL": [%s],\n' % ', '.join('(%r, %r)' % (o + '\n', nw + '\n') for o, nw in sites))
    f.write('}\n')
print(len(sites))
