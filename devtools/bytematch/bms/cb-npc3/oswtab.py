#!/usr/bin/env python3
"""Switch jump tables of one function in our object, cases grouped by target in block-layout order
(the object-file counterpart of swtab.py):  oswtab.py <obj.o> <mangled name>

Finds `jmp eax`-style dispatch through a .rodata table addressed with an R_386_GOTOFF relocation
in the function and reads the table's implicit addends (text offsets).
"""
import struct
import sys

import capstone
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

obj, name = sys.argv[1], sys.argv[2]
elf = ELFFile(open(obj, 'rb'))
symtab = elf.get_section_by_name('.symtab')
sym = next((s for s in symtab.iter_symbols() if s.name == name), None)
if sym is None:
    sys.exit('no such symbol')
text = elf.get_section(sym['st_shndx'])
start, size = sym['st_value'], sym['st_size']
code = text.data()[start:start + size]

relocs = {}
for sec in elf.iter_sections():
    if isinstance(sec, RelocationSection) and sec['sh_info'] == sym['st_shndx']:
        for r in sec.iter_relocations():
            relocs[r['r_offset']] = r

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
insns = list(cs.disasm(code, start))
for i, ins in enumerate(insns):
    if ins.mnemonic != 'cmp' or not ins.op_str.endswith(tuple('0123456789abcdefx')):
        continue
    try:
        n = int(ins.op_str.split(',')[1], 0)
    except ValueError:
        continue
    window = insns[i + 1:i + 5]
    if not window or window[0].mnemonic != 'ja':
        continue
    for w in window[1:]:
        if w.mnemonic == 'mov' and '*4' in w.op_str:
            for off in range(w.address, w.address + w.size):
                r = relocs.get(off)
                if r is None:
                    continue
                s = symtab.get_symbol(r['r_info_sym'])
                rsec = elf.get_section(s['st_shndx'])
                addend = struct.unpack('<i', code[off - start:off - start + 4])[0]
                base = s['st_value'] + addend
                data = rsec.data()
                rrel = {}
                for sec in elf.iter_sections():
                    if isinstance(sec, RelocationSection) and sec['sh_info'] == s['st_shndx']:
                        for rr in sec.iter_relocations():
                            rrel[rr['r_offset']] = symtab.get_symbol(rr['r_info_sym'])['st_value']
                tgts = [struct.unpack('<I', data[base + 4 * k:base + 4 * k + 4])[0] + rrel.get(base + 4 * k, 0)
                        for k in range(n + 1)]
                groups = {}
                for k, t in enumerate(tgts):
                    groups.setdefault(t, []).append(k)
                print(f'table at +0x{ins.address - start:x}: cases 0..{n}')
                for t in sorted(groups):
                    print(f'  +0x{t - start:x}: ' + ' '.join(hex(k) for k in groups[t]))
                break
            break
