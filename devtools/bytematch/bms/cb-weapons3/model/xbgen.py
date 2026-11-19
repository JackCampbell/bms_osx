#!/usr/bin/env python3
"""xbgen.py <src.cpp> <out.cpp> <method> <variants.py> [--replace]: model TU = the whole source file plus copies of one
in-class method (`virtual void <method>()` up to the next line that is exactly '\t}') as extra virtual methods
<method>_<key>. With --replace, writes one file per variant, <out>_<key>.cpp, with the method itself replaced (keeps
the TU's inline budget, so the unchanged variant reproduces the real object).

variants.py defines VARIANTS = { key: [(old, new), ...] }; each pair is a literal text replacement in the body
(every pair must apply). Score with mcmp.py <out.o> <retail name> '<method>_'."""
import os, sys

src, out, method, vfile = sys.argv[1:5]
replace = '--replace' in sys.argv
lines = open(src).read().split('\n')
import re
if '::' in method:  # out-of-line definition at column 0, ends at the next '}' line
    hrx = re.compile(r'^[\w:*& ]+?\b%s\(' % re.escape(method))
    end = '}'
else:
    hrx = re.compile(r'^\t(virtual )?[\w:*& ]+?\b%s\(' % re.escape(method))
    end = '\t}'
start = 0
if '/' in method:  # Class/Method: in-class definition inside 'class Class'
    cls, method = method.split('/')
    hrx = re.compile(r'^\t(virtual )?[\w:*& ]+?\b%s\(' % re.escape(method))
    start = next(k for k, l in enumerate(lines) if re.match(r'^class %s\b' % cls, l))
i = next(k for k in range(start, len(lines)) if hrx.match(lines[k]) and not lines[k].rstrip().endswith(';'))
head = lines[i]
j = next(k for k in range(i + 1, len(lines)) if lines[k] == end)
body = '\n'.join(lines[i:j + 1])
ns = {"__file__": os.path.abspath(vfile), "os": os}
exec(open(vfile).read(), ns)
copies = []
for key, edits in ns['VARIANTS'].items():
    b = body
    bad = False
    for old, new in edits:
        if old.startswith('\t'):  # whole lines: anchor at a line start so a less-indented copy doesn't match inside
            old, new = '\n' + old, '\n' + new
        if old not in b:
            print('variant %s: %r not found, skipped' % (key, old), file=sys.stderr)
            bad = True
            break
        b = b.replace(old, new)
    if bad:
        continue
    if replace:
        o = lines[:i] + b.split('\n') + lines[j + 1:]
        open('%s_%s.cpp' % (out[:-4], key), 'w').write('\n'.join(o))
        print('%s_%s.cpp' % (out[:-4], key))
        continue
    copies.append(b.replace(head, head.replace(method + '(', '%s_%s(' % (method, key), 1), 1))
if replace:
    sys.exit(0)
lines[j + 1:j + 1] = ['', *'\n\n'.join(copies).split('\n')]
open(out, 'w').write('\n'.join(lines))
