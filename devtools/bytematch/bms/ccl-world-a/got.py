#!/usr/bin/env python3
"""Resolve retail client.so GOT slots (ebx-relative operands) to the symbol or address they hold.

usage: got.py <ebx base 0x...> <offset> [...]    offsets like -0x10c or 0x4acbc
       got.py --pc <call-return 0x...> <add-imm 0x...> <offset> [...]
"""
import sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

import lane

args = sys.argv[1:]
if args[0] == '--pc':
    base = int(args[1], 16) + int(args[2], 16)
    args = args[3:]
else:
    base = int(args[0], 16)
    args = args[1:]
f = ELFFile(open(lane.RETAIL, 'rb'))
dynsym = f.get_section_by_name('.dynsym')
rel = {}
for s in f.iter_sections():
    if isinstance(s, RelocationSection):
        for r in s.iter_relocations():
            rel[r['r_offset']] = r
csv = {}
for line in open('/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.csv'):
    p = line.split(',')
    if p[0].startswith('0x'):
        csv[int(p[0], 16)] = p[2] or p[9] if len(p) > 9 else p[2]
for o in args:
    a = base + int(o, 16)
    r = rel.get(a)
    if r is None:
        print(o, hex(a), 'no relocation (direct data)')
        continue
    sym = dynsym.get_symbol(r['r_info_sym']) if r['r_info_sym'] else None
    if sym is not None and sym.name:
        print(o, hex(a), r.entry.r_info_type, sym.name, hex(sym['st_value']))
    else:
        for sec in f.iter_sections():
            if sec['sh_addr'] <= a < sec['sh_addr'] + sec['sh_size'] and sec['sh_type'] != 'SHT_NOBITS':
                d = sec.data()[a - sec['sh_addr']:a - sec['sh_addr'] + 4]
                v = int.from_bytes(d, 'little')
                print(o, hex(a), 'relative ->', hex(v), csv.get(v, ''))
                break
