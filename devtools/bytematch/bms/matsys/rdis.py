#!/usr/bin/env python3
"""Annotated disassembly of retail functions by (mangled or demangled) name regex.

usage: rdis.py [--retail SO] [--demangled] [--list] <regex> [max_funcs]

Resolves direct call/jmp targets (symtab and PLT), and ebx-relative operands
(GOT base = .got.plt) to data symbols, GOT slots (dynamic relocations) and string literals.
"""
import sys, re, argparse, subprocess, bisect, collections, struct
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/materialsystem_srv.so'


def demangle_all(names):
    p = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(names)]


class Img:
    def __init__(self, path):
        self.f = open(path, 'rb')
        e = self.e = ELFFile(self.f)
        self.secs = [(s['sh_addr'], s['sh_size'], s.name, s) for s in e.iter_sections() if s['sh_addr']]
        self.gotplt = e.get_section_by_name('.got.plt')['sh_addr']
        self.funcs, self.data = [], []
        for tn in ('.symtab', '.dynsym'):
            t = e.get_section_by_name(tn)
            if not t:
                continue
            for s in t.iter_symbols():
                if s['st_shndx'] == 'SHN_UNDEF' or not s.name:
                    continue
                ty = s['st_info']['type']
                if ty == 'STT_FUNC':
                    self.funcs.append((s['st_value'], s['st_size'], s.name))
                elif ty == 'STT_OBJECT':
                    self.data.append((s['st_value'], s['st_size'], s.name))
        self.funcs = sorted(set(self.funcs))
        self.data = sorted(set(self.data))
        self.daddr = [d[0] for d in self.data]
        self.faddr = {}
        for a, sz, n in self.funcs:
            self.faddr.setdefault(a, n)
        # GOT slots and PLT
        self.gotslot = {}
        dynsym = e.get_section_by_name('.dynsym')
        for s in e.iter_sections():
            if isinstance(s, RelocationSection):
                for r in s.iter_relocations():
                    if r['r_info_sym']:
                        self.gotslot[r['r_offset']] = dynsym.get_symbol(r['r_info_sym']).name
        plt = e.get_section_by_name('.plt')
        self.plt = {}
        if plt:
            d = plt.data()
            for off in range(16, len(d), 16):
                # jmp *X(%ebx): ff a3 <disp32>
                if d[off:off + 2] == b'\xff\xa3':
                    disp = struct.unpack('<I', d[off + 2:off + 6])[0]
                    n = self.gotslot.get(self.gotplt + disp)
                    if n:
                        self.plt[plt['sh_addr'] + off] = n + '@plt'

    def read(self, addr, n):
        for a, sz, nm, s in self.secs:
            if a <= addr < a + sz and s['sh_type'] != 'SHT_NOBITS':
                d = s.data()
                return d[addr - a:addr - a + n]
        return None

    def secname(self, addr):
        for a, sz, nm, s in self.secs:
            if a <= addr < a + sz:
                return nm
        return None

    def sym_at(self, addr):
        if addr in self.faddr:
            return self.faddr[addr]
        if addr in self.plt:
            return self.plt[addr]
        i = bisect.bisect_right(self.daddr, addr) - 1
        if i >= 0:
            a, sz, n = self.data[i]
            if a <= addr < a + max(sz, 1):
                return n + (f'+{addr - a:#x}' if addr != a else '')
        return None

    def describe(self, addr):
        if addr in self.gotslot:
            return 'GOT:' + self.gotslot[addr]
        if self.secname(addr) == '.got':
            v = struct.unpack('<I', self.read(addr, 4))[0]
            d = self.describe(v) if v else None
            return '&' + (d or hex(v))
        s = self.sym_at(addr)
        if s:
            return s
        if self.secname(addr) == '.rodata':
            b = self.read(addr, 120) or b''
            z = b.find(b'\0')
            t = b[:z if z >= 0 else 120]
            if len(t) >= 2 and all(32 <= c < 127 or c in (9, 10) for c in t):
                return repr(t.decode())
        return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--retail', default=RETAIL)
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--demangled', action='store_true', help='match regex against demangled names')
    ap.add_argument('pat')
    ap.add_argument('maxf', nargs='?', type=int, default=5)
    a = ap.parse_args()
    I = Img(a.retail)
    names = [n for _, _, n in I.funcs]
    dem = dict(zip(names, demangle_all(names)))
    rx = re.compile(a.pat)
    hits = [f for f in I.funcs if rx.search(dem[f[2]] if a.demangled else f[2]) and f[1]]
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    for addr, size, name in hits[:a.maxf]:
        print(f"== {dem[name]}  [{name}] @{addr:#x} size {size}")
        if a.list:
            continue
        code = I.read(addr, size)
        for ins in cs.disasm(code, addr):
            note = ''
            if ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_JUMP):
                if ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
                    t = ins.operands[0].imm
                    if not (addr <= t < addr + size):
                        s = I.sym_at(t)
                        note = dem.get(s, s) if s else ''
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_EBX:
                    d = I.describe((I.gotplt + op.mem.disp) & 0xffffffff)
                    if d:
                        note = dem.get(d, d)
            if not note and 'lea' == ins.mnemonic:
                pass
            print(f"  {ins.address:8x}: {ins.mnemonic:7} {ins.op_str:40} {('; ' + note) if note else ''}")


if __name__ == '__main__':
    main()
