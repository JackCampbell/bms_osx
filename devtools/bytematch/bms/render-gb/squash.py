#!/usr/bin/env python3
"""Shorten a names.py decompile for reading: drop the local declarations, fold command-buffer appends
(the m_pDataOut pointer at context +0x32c or the dynamic builder's pointer) into PUT(value) lines,
drop return-address stores (ppiVarN[-1] = &UNK_...) and turn ConMsg dump blocks into one DUMP line.

usage: squash.py in.c > out.c
"""
import re, sys

lines = open(sys.argv[1]).read().split('\n')
out, body = [], False
for ln in lines:
    if not body:
        if ln.strip() == '{':
            body = True
        out.append(ln) if not re.match(r'\s+\w[\w ]*\*?\s*\**\w+(\s*\[\d+\])?;$', ln) else None
        continue
    out.append(ln)
s = '\n'.join(out)
# return-address stores and arg-slot noise
s = re.sub(r'\n\s*\*?\(?\w*ppiVar\d+\)?\[-\d+\] = \(int \*\)&UNK_[0-9a-f]+;', '', s)
s = re.sub(r'\n\s*\*\(undefined \*\*\)\(\(int\)ppiVar\d+ \+ -\d+\) = &UNK_[0-9a-f]+;', '', s)
# context command buffer: base[0xcb] is m_pDataOut
cb = r'(\w+)\[0xcb\]'
s = re.sub(r'\*\((?:undefined4|int|float|undefined \*\*?) \*\)' + cb + r' = ([^;]+);', r'PUT(\2);', s)
s = re.sub(r'\n\s*(\w+) = (\w+)\[0xcb\];\n\s*\2\[0xcb\] = \1 \+ 4;\n\s*\*\((?:undefined4|int|float|undefined \*\*?) \*\)\(\1 \+ 4\) = ([^;]+);',
           r'\nPUT(\3);', s)
s = re.sub(r'\n\s*\w+\[0xcb\] = \w+\[0xcb\] \+ (?:4|0x[0-9a-f]+);', '', s)
# dynamic builder pointer (puStack_24 style)
s = re.sub(r'\n\s*(\w+) = (puStack_\w+) \+ 1;\n\s*\2 = \2 \+ 1;\n\s*\*\1 = ([^;]+);', r'\nPUT(\3);', s)
s = re.sub(r'\*(puStack_24) = ([^;]+);', r'PUT(\2);', s)
s = re.sub(r'\n\s*puStack_24 = puStack_24 \+ \d+;', '', s)
s = re.sub(r'\n\s*_Z6ConMsgPKcz@plt\(\);', ' DUMP;', s)
s = re.sub(r'\n\s*\n', '\n', s)
sys.stdout.write(s)
