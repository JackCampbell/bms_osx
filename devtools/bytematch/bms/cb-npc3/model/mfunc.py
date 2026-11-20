#!/usr/bin/env python3
"""mfunc.py <src.cpp> <out.cpp> <definition-start>... : reduced model TU of one or more functions of a source file.

Keeps the file's #include lines, file-scope prototypes, the ConVar definitions and int globals the functions use,
then the functions verbatim (each from its definition line to the next line that is exactly '}').
Edit the output by hand or with sed to make variants, then compile with ../model.sh.
"""
import re, sys

src = open(sys.argv[1]).read()
lines = src.splitlines()
funcs = []
for start in sys.argv[3:]:
    i = next(k for k, l in enumerate(lines) if l.startswith(start))
    j = next(k for k in range(i + 1, len(lines)) if lines[k] == '}')
    funcs.append('\n'.join(lines[i:j + 1]))
body = '\n\n'.join(funcs)
used = set(re.findall(r'\b\w+\b', body))
out = [l for l in lines if l.startswith('#include') and 'memdbgon' not in l]
out.append('#include "tier0/memdbgon.h"\n')
for l in lines:
    m = re.match(r'(static\s+)?ConVar\s+(\w+)\s*\(', l)
    if m and m.group(2) in used:
        out.append(l)
    m = re.match(r'int\s+(ACT_\w+|AE_\w+);', l)
    if m and m.group(1) in used:
        out.append(l)
    m = re.match(r'^(bool|void|int|float)\s+(\w+)\s*\(.*\);\s*$', l)
    if m and m.group(2) in used:
        out.append(l)
open(sys.argv[2], 'w').write('\n'.join(out) + '\n\n' + body + '\n')
