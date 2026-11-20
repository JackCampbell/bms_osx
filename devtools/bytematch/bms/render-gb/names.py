#!/usr/bin/env python3
"""Rename Vars_t indices and inline IMaterialVar accesses in a decompile (ghmin.py output).

usage: names.py in.c <header>:<struct> <info var> [<params var>] > out.c
  <info var>[N]  -> info.<field N>          (the Vars_t of int indices)
  <params var>[info.X] + 8 / + 0xc / + 0x1c -> P.X.int / P.X.float / P.X.type (3 = texture)
"""
import re, sys

src, hs, iv = sys.argv[1:4]
pv = sys.argv[4] if len(sys.argv) > 4 else None
hdr, sname = hs.split(':')
txt = open(hdr, encoding='latin-1').read()
body = re.search(r'struct\s+' + sname + r'\b[^{]*\{(.*?)\n\};', txt, re.S).group(1)
fields = re.findall(r'^\s*(?:int|float|bool)\s+(\w+)\s*;', body, re.M)
s = open(src).read()


def num(x):
    return int(x, 16) if x.startswith('0x') else int(x)


s = re.sub(re.escape(iv) + r'\[(0x[0-9a-f]+|\d+)\]',
           lambda m: 'info.' + fields[num(m.group(1))] if num(m.group(1)) < len(fields) else m.group(0), s)
s = re.sub(r'\*' + re.escape(iv) + r'\b', 'info.' + fields[0], s)
if pv:
    acc = {'8': 'int', '0xc': 'flt', '0x1c': 'type', '0x10': 'vec1', '0x14': 'vec2'}
    s = re.sub(r'\*\((?:int|float|byte|undefined4|uint) \*\)\(' + re.escape(pv) + r'\[(info\.\w+)\] \+ (8|0xc|0x1c|0x10|0x14)\)',
               lambda m: 'P[%s].%s' % (m.group(1), acc[m.group(2)]), s)
    s = re.sub(r'\(P\[(info\.\w+)\]\.type & 0xf\) == 3', r'IsTex(\1)', s)
    s = re.sub(r'\(P\[(info\.\w+)\]\.type & 0xf\) != 3', r'!IsTex(\1)', s)
    s = re.sub(re.escape(pv) + r'\[(info\.\w+)\]', r'params[\1]', s)
sys.stdout.write(s)
