#!/usr/bin/env python3
"""Call-sequence diff of two llvm-objdump -dr listings (retail .so range vs our .o range).

usage: calls.py RETAIL.s OURS.s [RETAIL_MAP]
RETAIL_MAP (ADDR NAME SIZE, e.g. client.lnx.retail.map.r3b) names a stripped module's targets.
Direct calls are named from the retail symbol or our relocation; virtual calls keep their
vtable offset. Prints only the differing runs.
"""
import difflib, re, subprocess, sys

MAP = {}
if len(sys.argv) > 3:
    for l in open(sys.argv[3]):
        if not l.startswith('#'):
            a, n, _ = l.split()
            MAP[int(a, 16)] = n


def calls(path):
    L = open(path).read().splitlines()
    out = []
    for i, l in enumerate(L):
        if '\tcall' not in l:
            continue
        if 'dword ptr' in l:
            c = re.sub(r'.*call\s+', '', l).strip()
        else:
            n = L[i + 1] if i + 1 < len(L) else ''
            m = re.search(r'R_386_\w+\s+(.*)', n) or re.search(r'<(.*)>', l)
            c = m.group(1) if m else l
            t = re.search(r'call\s+0x([0-9a-f]+)', l)
            if t and int(t.group(1), 16) in MAP:
                c = subprocess.run(['c++filt', MAP[int(t.group(1), 16)]], capture_output=True, text=True).stdout.strip()
        c = re.sub(r'@plt|-0x4$', '', c)
        out.append((l.split(':')[0].strip(), re.sub(r'\(.*', '', c)))
    return out


a, b = calls(sys.argv[1]), calls(sys.argv[2])
for op, i1, i2, j1, j2 in difflib.SequenceMatcher(a=[x[1] for x in a], b=[x[1] for x in b], autojunk=False).get_opcodes():
    if op != 'equal':
        print(f'{op}: retail', [f'{x[0]} {x[1][-60:]}' for x in a[i1:i2]])
        print(f'{"":{len(op)}}  ours  ', [f'{x[0]} {x[1][-60:]}' for x in b[j1:j2]])
