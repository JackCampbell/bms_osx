#!/usr/bin/env python3
"""Layout probe: rewrite one index class of a generated fxctmp9 .inc with its members and/or the
constructor's initialisations in another order (GetIndex is left alone, so the shader index is
unchanged). Pseudo-register numbering, and with it spill-slot assignment, can follow that order.

usage: incorder.py <in.inc> <out.inc> <Static|Dynamic> <members|ctor|both> <order>
<order>: 'reverse', or a comma-separated list of combo names (the rest keep their order after them).
"""
import re, sys

src, out, which, what, order = sys.argv[1:6]
text = open(src).read()
m = re.search(r'class (\w+)_%s_Index\n\{\n' % which, text)
start = m.end()
ctor = re.search(r'public:\n\t\w+_%s_Index\([^)]*\)\n\t\{\n' % which, text[start:])
cstart, cbody = start + ctor.start(), start + ctor.end()
cend = text.index('\n\t}\n', cbody)
chunks = re.split(r'(?=private:\n\tint m_n)', text[start:cstart])
head, chunks = chunks[0], chunks[1:]
names = [re.match(r'private:\n\tint m_n(\w+);', c).group(1) for c in chunks]
inits = re.findall(r'(?:#ifdef _DEBUG\n\t\tm_b\w+ = \w+;\n#endif // _DEBUG\n)?\t\tm_n(\w+) = 0;\n', text[cbody:cend + 1])
iblocks = re.findall(r'(?:#ifdef _DEBUG\n\t\tm_b\w+ = \w+;\n#endif // _DEBUG\n)?\t\tm_n\w+ = 0;\n', text[cbody:cend + 1])
assert len(iblocks) == len(names), (len(iblocks), len(names))
if order == 'reverse':
    new = names[::-1]
else:
    first = [x for x in order.split(',') if x in names]
    new = first + [x for x in names if x not in first]
if what in ('members', 'both'):
    chunks = [chunks[names.index(x)] for x in new]
if what in ('ctor', 'both'):
    iblocks = [iblocks[inits.index(x)] for x in new]
body = ''.join(iblocks).rstrip('\n')
text = text[:start] + head + ''.join(chunks) + text[cstart:cbody] + body + text[cend:]
open(out, 'w').write(text)
