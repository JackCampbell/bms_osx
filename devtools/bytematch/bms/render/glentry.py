#!/usr/bin/env python3
"""Recover retail's COpenGLEntryPoints member list (glfuncs.h order) from libtogl.so.

The constructor inlines every CDynamicFunctionOpenGL lookup as
`gGL_GetProcAddressCallback(name, m_bHave_<ext>, bRequired, NULL)` followed by a store of the
result to the member, and every GL_EXT as a call with the extension name whose result is stored
as a byte. A linear scan with register/stack-slot tracking pairs names with member offsets
(cold lookups placed after the hot path are self-contained blocks, so linear order is enough).

usage: glentry.py <libtogl.so> <ctor addr> <ctor size>
Prints `offset kind name ext-offset required` sorted by offset (kind F = function, E = extension).
"""
import sys
from elftools.elf.elffile import ELFFile
import capstone
from capstone import x86

path, addr, size = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3])
e = ELFFile(open(path, 'rb'))
secs = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] in ('SHT_PROGBITS', 'SHT_NOBITS') and s['sh_type'] != 'SHT_NOBITS']
gotplt = e.get_section_by_name('.got.plt')['sh_addr']


def read(a, n):
    for base, data in secs:
        if base <= a < base + len(data):
            return data[a - base:a - base + n]
    return None


def cstr(a):
    b = read(a, 120)
    if not b or b.find(b'\0') <= 0:
        return None
    s = b[:b.find(b'\0')]
    return s.decode() if all(32 <= c < 127 for c in s) else None


cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
cs.detail = True
R = {}            # register -> value
STK = {}          # esp offset -> value
SPILL = {}        # ebp offset -> value
res = {}          # offset -> (kind, name, ext_off, req)
THIS = {x86.X86_REG_ESI, x86.X86_REG_EDI}
code = read(addr, size)


def val(i, op):
    if op.type == x86.X86_OP_REG:
        return R.get(op.reg)
    if op.type == x86.X86_OP_IMM:
        return ('imm', op.imm)
    if op.type == x86.X86_OP_MEM and op.mem.base == x86.X86_REG_EBP and op.mem.index == 0:
        return SPILL.get(op.mem.disp)
    return None


for i in cs.disasm(code, addr):
    ops = i.operands
    if i.mnemonic == 'lea' and ops[1].mem.index == 0:
        m = ops[1].mem
        if m.base == x86.X86_REG_EBX:
            s = cstr(gotplt + m.disp)
            R[ops[0].reg] = ('str', s) if s else None
        elif m.base in THIS:
            R[ops[0].reg] = ('this', m.disp)
        else:
            R[ops[0].reg] = None
        continue
    if i.mnemonic == 'mov' and len(ops) == 2:
        d, s = ops
        if d.type == x86.X86_OP_REG:
            R[d.reg] = val(i, s)
            continue
        if d.type == x86.X86_OP_MEM and d.mem.index == 0:
            v = val(i, s)
            if d.mem.base == x86.X86_REG_ESP:
                STK[d.mem.disp] = v
            elif d.mem.base == x86.X86_REG_EBP:
                SPILL[d.mem.disp] = v
            elif d.mem.base in THIS and v and v[0] == 'ret':
                kind = 'F' if d.size == 4 else 'E'
                res.setdefault(d.mem.disp, (kind,) + v[1:])
            continue
    if i.mnemonic == 'call':
        a0 = STK.get(0)
        name = a0[1] if a0 and a0[0] == 'str' else None
        a1, a2 = STK.get(4), STK.get(8)
        ext = a1[1] if a1 and a1[0] == 'this' else (a1[1] if a1 and a1[0] == 'imm' else None)
        req = a2[1] if a2 and a2[0] == 'imm' else None
        for r in (x86.X86_REG_EAX, x86.X86_REG_ECX, x86.X86_REG_EDX):
            R[r] = None
        if name and (name.startswith('gl') or name.startswith('GL') or name.startswith('WGL')):
            R[x86.X86_REG_EAX] = ('ret', name, ext, req)
        continue
    # anything else writing a register clobbers it
    for op in ops[:1]:
        if op.type == x86.X86_OP_REG:
            R[op.reg] = None

for off in sorted(res):
    k, name, ext, req = res[off]
    print(f"{off:#06x} {k} {name} {ext if ext is None else hex(ext) if k == 'F' else ext} {req}")
