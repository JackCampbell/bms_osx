#!/usr/bin/env python3
"""List retail functions that load local symbols through the GOT (`[ebx +/- d]` hitting a
.got slot with an R_386_RELATIVE relocation), e.g. vtables compiled as external.

usage: gotrefs.py <retail.so> [symbol-substring-filter]
Prints: target symbol <- function (one line each).
"""
import sys, struct, bisect, re
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone

e = ELFFile(open(sys.argv[1], 'rb'))
flt = sys.argv[2] if len(sys.argv) > 2 else ''
gotplt = e.get_section_by_name('.got.plt')['sh_addr']
got = e.get_section_by_name('.got')
gd, ga = got.data(), got['sh_addr']
syms = sorted((s['st_value'], s['st_size'], s.name) for s in e.get_section_by_name('.symtab').iter_symbols()
              if s['st_size'] and s['st_value'])
st = [x[0] for x in syms]
slots = {}
for sec in e.iter_sections():
    if isinstance(sec, RelocationSection):
        for r in sec.iter_relocations():
            o = r['r_offset']
            if ga <= o < ga + len(gd) and r['r_info_type'] == 8:
                v = struct.unpack_from('<I', gd, o - ga)[0]
                i = bisect.bisect_right(st, v) - 1
                if i >= 0 and v < syms[i][0] + syms[i][1] and flt in syms[i][2]:
                    slots[o] = syms[i][2]
text = e.get_section_by_name('.text')
td, tb = text.data(), text['sh_addr']
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
for fa, fs, fn in syms:
    if not (tb <= fa < tb + len(td)) or fs == 0:
        continue
    seen = set()
    for x in md.disasm(td[fa - tb:fa - tb + fs], fa):
        for op in x.operands:
            if op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_EBX and op.mem.index == 0:
                t = slots.get(gotplt + op.mem.disp)
                if t and t not in seen:
                    seen.add(t)
                    print(t, '<-', fn)
