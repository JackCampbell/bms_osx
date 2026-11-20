#!/usr/bin/env python3
# inlall.py <dump.inline>: every small-function inline decision in heap order:
# idx, badness, callee size, growth, caller <- callee, outcome; plus the running overall size if printed
import re, sys
L = open(sys.argv[1], errors='replace').read().split('\n')
def short(s):
    s = re.sub(r'\(.*?\)( const)?', '', s)
    return s.split(' ')[-1]
n = 0
for i, l in enumerate(L):
    m = re.match(r'Considering (.*) with (\d+) size', l)
    if not m: continue
    t = L[i + 1]
    c = re.search(r'to be inlined into (.*) in (\S+)$', t)
    if not c: continue
    bad = '?'; out = '?'; growth = '?'
    for j in range(i + 2, min(i + 60, len(L))):
        b = re.search(r'Estimated badness is (\S+),', L[j])
        if b: bad = b.group(1)
        g = re.search(r'size growth (-?\d+)', L[j])
        if g: growth = g.group(1)
        if 'Inlined into' in L[j] and 'now has' in L[j]:
            out = 'INL'; break
        if 'not inlinable' in L[j] or (L[j].strip().startswith('not inlined') ):
            out = 'NO: ' + L[j].split(', ')[-1][:45]; break
        if L[j].startswith('Considering'): break
    n += 1
    print('%4d %12s %4s %5s  %s <- %s  [%s]  %s' % (n, bad, m.group(2), growth, short(c.group(1)), short(m.group(1)), c.group(2).split('/')[-1], out))
