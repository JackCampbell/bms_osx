#!/usr/bin/env python3
"""Guess return kinds of retail functions from how they leave a value: rettype.py REGEX...

bool: setcc/movzx into al or 'mov eax, 0/1' only; float: x87 load before ret (fld/fild);
int/ptr: other eax writes before ret; void: eax untouched on every path to ret. Heuristic only.
"""
import re
import subprocess
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
PY = os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python')
RDIS = os.path.join(TREE, 'devtools/bytematch/bms/server/rdis.py')

txt = subprocess.run([PY, RDIS, '--max', '400'] + sys.argv[1:], capture_output=True, text=True).stdout
funcs = re.split(r'^== ', txt, flags=re.M)[1:]
for f in funcs:
    head, body = f.split('\n', 1)
    ins = [re.sub(r'^\s*[0-9a-f]+\s+', '', l).split(';')[0].strip() for l in body.splitlines() if l.strip()]
    kinds = set()
    for i, l in enumerate(ins):
        if not l.startswith('ret'):
            continue
        # walk back over epilogue
        j = i - 1
        while j >= 0 and re.match(r'(pop|add\s+esp|lea\s+esp|leave|mov\s+ebp)', ins[j]):
            j -= 1
        window = ins[max(0, j - 6):j + 1]
        w = ' | '.join(window)
        if re.search(r'\bf(ld|ild|ldz|ld1|stp st\(0\))', w) and 'fstp' not in w.split('|')[-1]:
            kinds.add('float')
        elif re.search(r'set\w+\s+al|movzx\s+eax, al|mov\s+al,|xor\s+eax, eax|mov\s+eax, [01]$|test\s+al, al', w):
            kinds.add('bool?')
        elif re.search(r'(mov|lea|xor|movzx|movsx|cmov\w*|add|sub|and|or)\s+eax,', w) or 'call' in window[-1:][0] if window else False:
            kinds.add('int/ptr')
        else:
            kinds.add('void?')
    name = head.split()[0]
    dem = subprocess.run(['c++filt', name], capture_output=True, text=True).stdout.strip()
    print(f"{'/'.join(sorted(kinds)):16} {dem}")
