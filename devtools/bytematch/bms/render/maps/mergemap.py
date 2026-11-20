#!/usr/bin/env python3
"""Overlay this lane's name corrections on a symbol-survey map.

usage: mergemap.py <base .lnx.map> <fix file> <retail .so> <out map>
Fix file lines: ADDR NAME [note...] (whitespace separated, '#' comments). Base entries at a fixed
address or with a fixed name are dropped; fixed entries get their size from .eh_frame and
confidence 0.99 (method render-fix).
"""
import sys
from elftools.elf.elffile import ELFFile

base, fix, so, out = sys.argv[1:5]
fde = {}
for e in ELFFile(open(so, 'rb')).get_dwarf_info().EH_CFI_entries():
    h = getattr(e, 'header', None)
    if h is not None and 'initial_location' in h:
        fde[h['initial_location']] = h['address_range']
fixes = {}
for line in open(fix):
    line = line.split('#', 1)[0].split()
    if len(line) >= 2:
        fixes[int(line[0], 16)] = line[1]
names = set(fixes.values())
if len(names) != len(fixes):
    seen = {}
    for a, n in sorted(fixes.items()):
        if n in seen:
            print(f'mergemap: {n} fixed at both {seen[n]:#x} and {a:#x}', file=sys.stderr)
        seen[n] = a
    sys.exit(1)
with open(out, 'w') as w:
    for line in open(base):
        p = line.split('\t')
        if len(p) >= 3 and p[0].startswith('0x') and (int(p[0], 16) in fixes or p[1] in names):
            continue
        w.write(line)
    for a, n in sorted(fixes.items()):
        w.write(f"{a:#010x}\t{n}\t{fde[a]}\t0.99\trender-fix\tbms-render lane correction\n")
