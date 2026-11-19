#!/usr/bin/env python3
"""Reorder the top-level function definitions of a .cpp to a given order of names.
usage: reorder_defs.py file.cpp name1 name2 ...   (names as 'Class::method' or '~Class'; unlisted
definitions keep their relative order after the listed ones' block start)
Definitions are recognised as a line at column 0 containing 'Class::name(' up to the matching
closing brace at column 0."""
import re, sys
path, order = sys.argv[1], sys.argv[2:]
lines = open(path).read().split('\n')
# split into header (before first definition) and chunks
chunks = []; cur = []; head = None
i = 0
starts = []
for idx, l in enumerate(lines):
    if re.match(r'^(?=[A-Za-z])(?:.*?[\s*&])?\w+::~?\w+\s*\(', l) and not l.rstrip().endswith(';'):
        starts.append(idx)
if not starts: sys.exit('no definitions')
head = lines[:starts[0]]
bounds = []
for n, s in enumerate(starts):
    # find end: first line == '}' after s
    e = s
    while lines[e] != '}': e += 1
    nxt = starts[n + 1] if n + 1 < len(starts) else len(lines)
    bounds.append((s, e, nxt))
defs = []
for s, e, nxt in bounds:
    m = re.search(r'(\w+::~?\w+)\s*\(', lines[s])
    defs.append((m.group(1), lines[s:nxt]))
tail_extra = []
names = [d[0] for d in defs]
used = set()
out = []
for o in order:
    for k, (n, body) in enumerate(defs):
        if n == o and k not in used:
            out.append(body); used.add(k); break
    else:
        sys.exit('not found: ' + o)
rest = [body for k, (n, body) in enumerate(defs) if k not in used]
res = head + [l for b in out + rest for l in b]
open(path, 'w').write('\n'.join(res))
print('reordered', len(out), 'kept', len(rest))
