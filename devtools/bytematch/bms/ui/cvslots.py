#!/usr/bin/env python3
"""Stack slot and string argument of every call to one constructor (default ConVarRef(const char*))
in a function, for comparing GCC's stack-slot sharing between a compiled object and retail.

usage: cvslots.py <obj.o> <symbol> [--callee SYM]
       cvslots.py <retail.so> <addr> <size> [--callee-addr ADDR]

Prints "frame-offset  string" per call in code order. Tracks `leal disp(%ebp)` into registers and
their spills, and string addresses formed from %ebx (GOT-relative in retail, GOTOFF relocations in
objects).
"""
import sys, argparse
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM, X86_OP_REG, X86_OP_IMM
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection

ap = argparse.ArgumentParser()
ap.add_argument('file')
ap.add_argument('what')
ap.add_argument('size', nargs='?')
ap.add_argument('--callee', default='_ZN9ConVarRefC1EPKc')
ap.add_argument('--callee-addr', default='0x2afaa0')
a = ap.parse_args()

f = open(a.file, 'rb')
e = ELFFile(f)
md = Cs(CS_ARCH_X86, CS_MODE_32)
md.detail = True


def cstr(sec, off):
    d = sec.data()
    end = d.index(b'\0', off)
    return d[off:end].decode('latin1')


if a.size is None:
    # object file
    symtab = e.get_section_by_name('.symtab')
    syms = list(symtab.iter_symbols())
    fn = next(s for s in syms if s.name == a.what and s['st_info']['type'] == 'STT_FUNC')
    sec = e.get_section(fn['st_shndx'])
    base = fn['st_value']
    code = sec.data()[base:base + fn['st_size']]
    relocs = {}
    rs = e.get_section_by_name('.rel' + sec.name)
    for r in rs.iter_relocations():
        relocs[r['r_offset']] = r

    def reloc_at(addr, length):
        for o in range(addr, addr + length):
            if o in relocs:
                return relocs[o], o
        return None, None

    def string_of(insn):
        r, o = reloc_at(insn.address, insn.size)
        if r is None:
            return None
        s = syms[r['r_info_sym']]
        tsec = e.get_section(s['st_shndx']) if isinstance(s['st_shndx'], int) else None
        if tsec is None:
            return None
        add = int.from_bytes(sec.data()[o:o + 4], 'little', signed=True)
        try:
            return cstr(tsec, s['st_value'] + add)
        except Exception:
            return None

    def is_callee(insn):
        r, _ = reloc_at(insn.address, insn.size)
        return r is not None and syms[r['r_info_sym']].name == a.callee
else:
    base = int(a.what, 0)
    size = int(a.size, 0)
    text = e.get_section_by_name('.text')
    code = text.data()[base - text['sh_addr']:base - text['sh_addr'] + size]
    got = e.get_section_by_name('.got.plt')['sh_addr']
    secs = [s for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] == 'SHT_PROGBITS']
    callee = int(a.callee_addr, 0)

    def string_of(insn):
        for op in insn.operands:
            if op.type == X86_OP_MEM and insn.reg_name(op.mem.base) == 'ebx':
                addr = got + op.mem.disp
                for s in secs:
                    if s['sh_addr'] <= addr < s['sh_addr'] + s['sh_size']:
                        try:
                            return cstr(s, addr - s['sh_addr'])
                        except Exception:
                            return None
        return None

    def is_callee(insn):
        return insn.operands and insn.operands[0].type == X86_OP_IMM and insn.operands[0].imm == callee

regs = {}      # reg -> ('slot', disp) or ('str', s)
spill = {}     # ebp disp -> value
# pre-pass: frame addresses spilled anywhere in the function (blocks may be laid out after their uses)
pre, last_lea = {}, {}
for insn in md.disasm(code, base):
    ops = insn.operands
    if insn.mnemonic == 'lea' and ops[1].type == X86_OP_MEM and ops[1].mem.base \
            and insn.reg_name(ops[1].mem.base) == 'ebp':
        last_lea[insn.reg_name(ops[0].reg)] = ops[1].mem.disp
    elif insn.mnemonic == 'mov' and len(ops) == 2 and ops[1].type == X86_OP_REG and ops[0].type == X86_OP_MEM \
            and ops[0].mem.base and insn.reg_name(ops[0].mem.base) == 'ebp' \
            and insn.reg_name(ops[1].reg) in last_lea:
        pre.setdefault(ops[0].mem.disp, ('slot', last_lea[insn.reg_name(ops[1].reg)]))
    elif ops and ops[0].type == X86_OP_REG:
        last_lea.pop(insn.reg_name(ops[0].reg), None)
spill.update(pre)
args = {}      # esp disp -> value
for insn in md.disasm(code, base):
    m = insn.mnemonic
    ops = insn.operands
    if m == 'lea' and ops[1].type == X86_OP_MEM:
        dst = insn.reg_name(ops[0].reg)
        b = insn.reg_name(ops[1].mem.base) if ops[1].mem.base else None
        if b == 'ebp':
            regs[dst] = ('slot', ops[1].mem.disp)
        elif b == 'ebx':
            s = string_of(insn)
            regs[dst] = ('str', s) if s is not None else None
        else:
            regs[dst] = None
    elif m == 'mov' and len(ops) == 2:
        src, dst = ops[1], ops[0]
        val = None
        if src.type == X86_OP_REG:
            val = regs.get(insn.reg_name(src.reg))
        elif src.type == X86_OP_MEM and src.mem.base and insn.reg_name(src.mem.base) == 'ebp':
            val = spill.get(src.mem.disp, pre.get(src.mem.disp))
        if dst.type == X86_OP_REG:
            regs[insn.reg_name(dst.reg)] = val
        elif dst.type == X86_OP_MEM and dst.mem.base:
            b = insn.reg_name(dst.mem.base)
            if b == 'ebp':
                spill[dst.mem.disp] = val
            elif b == 'esp':
                args[dst.mem.disp] = val
    elif m == 'call':
        if is_callee(insn):
            s0, s1 = args.get(0), args.get(4)
            slot = hex(s0[1]) if s0 and s0[0] == 'slot' else '?'
            st = s1[1] if s1 and s1[0] == 'str' else '?'
            print(f'{insn.address:#x}  {slot:>7}  {st}')
        for r in ('eax', 'ecx', 'edx'):
            regs.pop(r, None)
        args.clear()
    else:
        if ops and ops[0].type == X86_OP_REG:
            regs.pop(insn.reg_name(ops[0].reg), None)
