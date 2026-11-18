#!/usr/bin/env python3
"""Annotated disassembly of retail functions from a symbol-rich i386 ELF (server_srv.so).

usage: rdis.py [--so PATH] [--demangled] [--max N] <regex> [...]
Matches mangled names (or demangled with --demangled). Calls and jumps are labelled with
the target symbol (PLT slots by their import), and `@GOTOFF` displacements from %ebx with
the symbol or string they address.
"""
import argparse
import bisect
import re
import subprocess

import capstone
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'


class Image:
    def __init__(self, path):
        f = open(path, 'rb')
        e = ELFFile(f)
        self.secs = [(s['sh_addr'], s['sh_size'], s.name, s) for s in e.iter_sections() if s['sh_addr']]
        self.data = {}
        for a, n, name, s in self.secs:
            if s['sh_type'] != 'SHT_NOBITS':
                self.data[name] = (a, s.data())
        self.got = e.get_section_by_name('.got.plt')['sh_addr']
        self.syms = {}
        for tn in ('.symtab', '.dynsym'):
            t = e.get_section_by_name(tn)
            for s in t.iter_symbols():
                if s['st_value'] and s.name and s['st_shndx'] != 'SHN_UNDEF':
                    self.syms.setdefault(s['st_value'], (s.name, s['st_size'], s['st_info']['type']))
        self.addrs = sorted(self.syms)
        self.plt = {}
        plt = e.get_section_by_name('.plt')
        relplt = e.get_section_by_name('.rel.plt')
        dyn = e.get_section_by_name('.dynsym')
        if plt and relplt:
            for i, r in enumerate(relplt.iter_relocations()):
                self.plt[plt['sh_addr'] + 16 * (i + 1)] = dyn.get_symbol(r['r_info_sym']).name
        self.funcs = [(v[0], a, v[1]) for a, v in self.syms.items() if v[2] == 'STT_FUNC' and v[1]]
        self.gotent = {}
        got = e.get_section_by_name('.got')
        reldyn = e.get_section_by_name('.rel.dyn')
        if got is not None and reldyn is not None:
            lo, hi = got['sh_addr'], got['sh_addr'] + got['sh_size']
            for r in reldyn.iter_relocations():
                if lo <= r['r_offset'] < hi:
                    if r['r_info_sym']:
                        self.gotent[r['r_offset']] = dyn.get_symbol(r['r_info_sym']).name + '@GOT'
                    else:
                        v = int.from_bytes(self.bytes_at(r['r_offset'], 4), 'little')
                        self.gotent[r['r_offset']] = (self.name_at(v) or hex(v)) + '@GOT'

    def name_at(self, addr):
        if addr in self.plt:
            return self.plt[addr] + '@plt'
        i = bisect.bisect_right(self.addrs, addr) - 1
        if i >= 0:
            a = self.addrs[i]
            n, sz, _ = self.syms[a]
            if addr == a:
                return n
            if addr < a + max(sz, 1):
                return f'{n}+{addr - a:#x}'
        for a, n, name, _ in self.secs:
            if a <= addr < a + n:
                if name in ('.rodata',) and name in self.data:
                    base, d = self.data[name]
                    o = addr - base
                    end = d.find(b'\0', o)
                    s = d[o:end]
                    if 0 < len(s) < 200 and all(32 <= c < 127 or c in (9, 10) for c in s):
                        return repr(s.decode())
                return f'{name}+{addr - a:#x}'
        return None

    def bytes_at(self, addr, size):
        for name, (a, d) in self.data.items():
            if a <= addr and addr + size <= a + len(d):
                return d[addr - a:addr - a + size]


def demangle(names):
    out = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    return dict(zip(names, out))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--so', default=SO)
    ap.add_argument('--demangled', action='store_true')
    ap.add_argument('--max', type=int, default=3)
    ap.add_argument('patterns', nargs='+')
    a = ap.parse_args()
    im = Image(a.so)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    dm = demangle([f[0] for f in im.funcs]) if a.demangled else {}
    for pat in a.patterns:
        rx = re.compile(pat)
        hits = [f for f in im.funcs if rx.search(dm.get(f[0], f[0]) if a.demangled else f[0])]
        for name, addr, size in sorted(hits, key=lambda f: f[1])[:a.max]:
            print(f'== {name} @{addr:#x} size {size}')
            for ins in cs.disasm(im.bytes_at(addr, size), addr):
                note = ''
                if ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_JUMP):
                    op = ins.operands[0] if ins.operands else None
                    if op is not None and op.type == capstone.x86.X86_OP_IMM and not (addr <= op.imm < addr + size):
                        note = im.name_at(op.imm) or ''
                else:
                    for op in ins.operands:
                        if op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_EBX \
                                and op.mem.index == 0:
                            t = (im.got + op.mem.disp) & 0xffffffff
                            note = im.gotent.get(t) or im.name_at(t) or ''
                print(f'  {ins.address:8x}  {ins.mnemonic:7} {ins.op_str:40} {("; " + note) if note else ""}')


if __name__ == '__main__':
    main()
