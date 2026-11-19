#!/usr/bin/env python3
"""List the string references and member stores of one retail function, in order (PIC i386:
ebx = GOT base from the get_pc_thunk sequence). Used to recover table layouts such as the
COpenGLEntryPoints members (each GL_FUNC looks its name up and stores the pointer at its offset).

usage: strstores.py <retail.so> <hex addr> <size> [--stores-only]
Prints `S <string>` for each string operand and `W <base>+<off> <size>` for each store to
[reg + disp] (reg other than esp/ebp).
"""
import sys, re
from elftools.elf.elffile import ELFFile
import capstone
from capstone import x86

path, addr, size = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3])
f = open(path, 'rb')
e = ELFFile(f)
secs = [(s['sh_addr'], s.data(), s.name) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] == 'SHT_PROGBITS']
gotplt = e.get_section_by_name('.got.plt')['sh_addr']


def read(a, n):
    for base, data, _ in secs:
        if base <= a < base + len(data):
            return data[a - base:a - base + n]
    return None


def cstr(a):
    b = read(a, 200)
    if not b or b.find(b'\0') <= 0:
        return None
    s = b[:b.find(b'\0')]
    return s.decode() if all(32 <= c < 127 for c in s) else None


cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
cs.detail = True
code = read(addr, size)
for i in cs.disasm(code, addr):
    for op in i.operands:
        if op.type == x86.X86_OP_MEM and op.mem.base == x86.X86_REG_EBX and op.mem.index == 0:
            s = cstr(gotplt + op.mem.disp)
            if s is not None:
                print(f"S {s}")
    if i.mnemonic.startswith('mov') and i.operands and i.operands[0].type == x86.X86_OP_MEM:
        m = i.operands[0].mem
        if m.base not in (x86.X86_REG_ESP, x86.X86_REG_EBP, x86.X86_REG_EBX, 0) and m.index == 0:
            print(f"W {i.reg_name(m.base)}+{m.disp:#x} {i.operands[0].size}")
