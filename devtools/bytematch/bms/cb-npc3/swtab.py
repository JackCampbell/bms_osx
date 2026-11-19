#!/usr/bin/env python3
"""Retail switch jump tables of one function, cases sorted by target address (= block layout order):
swtab.py <mangled name>

Finds `lea eax,[reg-K]; cmp eax,N; ja; mov eax,[ebx+eax*4+T]; add eax,ebx; jmp eax` sequences and
prints, for each table, the case values grouped by target in address order.
"""
import re
import struct
import sys

import capstone
from elftools.elf.elffile import ELFFile

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
f = open(SO, 'rb')
elf = ELFFile(f)
sym = None
for s in elf.get_section_by_name('.symtab').iter_symbols():
    if s.name == sys.argv[1]:
        sym = s
        break
if sym is None:
    sys.exit('no such symbol')


def read(addr, n):
    for sec in elf.iter_sections():
        a = sec['sh_addr']
        if a and a <= addr < a + sec['sh_size'] and sec['sh_type'] != 'SHT_NOBITS':
            f.seek(sec['sh_offset'] + addr - a)
            return f.read(n)


start, size = sym['st_value'], sym['st_size']
code = read(start, size)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
ins = list(md.disasm(code, start))
ebx = None
for i, x in enumerate(ins):
    if x.mnemonic == 'call' and 'get_pc_thunk.bx' not in x.op_str:
        try:
            tgt = int(x.op_str, 16)
        except ValueError:
            tgt = None
        if tgt is not None and ebx is None and i + 1 < len(ins) and ins[i + 1].mnemonic == 'add' \
                and ins[i + 1].op_str.startswith('ebx,'):
            ebx = x.address + x.size + int(ins[i + 1].op_str.split(',')[1], 16)
    if x.mnemonic == 'jmp' and x.op_str in ('eax', 'edx', 'ecx', 'esi', 'edi'):
        # walk back for the table load and the bound
        bound = base = bias = None
        for y in reversed(ins[max(0, i - 8):i]):
            m = re.match(r'dword ptr \[ebx \+ (\w+)\*4 ([+-]) (0x[0-9a-f]+)\]', y.op_str.split(', ', 1)[-1])
            if y.mnemonic == 'mov' and m:
                base = int(m.group(3), 16) * (1 if m.group(2) == '+' else -1)
            if y.mnemonic == 'cmp' and bound is None:
                bound = int(y.op_str.split(',')[1], 16)
            if y.mnemonic == 'lea' and bias is None:
                m2 = re.search(r'\[\w+ ([+-]) (0x[0-9a-f]+)\]', y.op_str)
                if m2:
                    bias = -int(m2.group(2), 16) if m2.group(1) == '-' else int(m2.group(2), 16)
        if base is None or bound is None or ebx is None:
            continue
        bias = -(bias or 0)
        targets = {}
        for k in range(bound + 1):
            off = struct.unpack('<i', read(ebx + base + 4 * k, 4))[0]
            targets.setdefault((ebx + off) & 0xffffffff, []).append(k + bias)
        print(f'table at {x.address:#x}: cases {bias}..{bound + bias}')
        for t in sorted(targets):
            print(f'  {t:#x} (+{t - start:#x}): ' + ' '.join(hex(v) for v in targets[t]))
