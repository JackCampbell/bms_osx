#!/usr/bin/env python3
"""Print retail server_srv.so vtable slots by byte offset.

usage: vtslot.py CLASS-mangled-vtable-symbol 0x234 0x244 ...   (e.g. _ZTV16CBlackMesaPlayer)
Slot offsets are as seen in `call [eax + off]` (relative to the address point, vtable+8).
"""
import struct, sys
from elftools.elf.elffile import ELFFile

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
f = ELFFile(open(SO, 'rb'))
syms = {}
byaddr = {}
for sec in f.iter_sections():
    if sec.name in ('.symtab', '.dynsym'):
        for s in sec.iter_symbols():
            if s['st_value']:
                syms.setdefault(s.name, s['st_value'])
                byaddr.setdefault(s['st_value'], s.name)
rel = {}
for sec in f.iter_sections():
    if sec.header['sh_type'] == 'SHT_REL':
        st = f.get_section(sec['sh_link'])
        for r in sec.iter_relocations():
            if r['r_info_sym']:
                rel[r['r_offset']] = st.get_symbol(r['r_info_sym']).name


def read(addr):
    for seg in f.iter_segments():
        if seg['p_type'] == 'PT_LOAD' and seg['p_vaddr'] <= addr < seg['p_vaddr'] + seg['p_filesz']:
            f.stream.seek(addr - seg['p_vaddr'] + seg['p_offset'])
            return struct.unpack('<I', f.stream.read(4))[0]


base = syms[sys.argv[1]] + 8
for o in sys.argv[2:]:
    a = base + int(o, 0)
    print(o, rel.get(a) or byaddr.get(read(a), hex(read(a) or 0)))
