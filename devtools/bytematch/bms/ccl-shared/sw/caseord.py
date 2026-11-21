#!/usr/bin/env python3
"""caseord.py <symbol> <regex> <obj.o>...: order of string operands matching <regex> in one function, retail
first then each object (shows switch case-block placement)."""
import re, sys, fdiff
sym, rx = sys.argv[1], re.compile(sys.argv[2])
def pick(lines):
    out = []
    for _, _, k in lines:
        m = rx.search(k)
        if m:
            out.append(m.group(m.lastindex or 0))
    return out
im = fdiff.retail_image()
a, s = im.names[sym]
print('%-22s %s' % ('retail', ' '.join(pick(fdiff.retail_lines(im, a, s)))))
for f in sys.argv[3:]:
    o = fdiff.Obj(f)
    for n, sh, st, sz in o.funcs:
        if n == sym:
            print('%-22s %s' % (f.split('/')[-1][-22:], ' '.join(pick(o.lines(sh, st, sz)))))
