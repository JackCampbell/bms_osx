#!/usr/bin/env python3
"""Annotated disassembly of a retail render-module function: GOT-relative operands resolved to
strings, map names or PLT/GOT symbols, so call sequences read like source.

usage: rdis.py -m <togl|shaderapidx9|dbg|dx9> <symbol regex | 0xaddr> [--max N] [--calls]
--calls prints only calls with the string/symbol arguments stored just before them.
"""
import sys, re, argparse, subprocess
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone

BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'


def mapfile(lib):
    """The survey map with this lane's corrections (maps/merged.sh) when there are any."""
    import subprocess, os
    here = os.path.dirname(os.path.abspath(__file__))
    return subprocess.run([os.path.join(here, 'maps', 'merged.sh'), lib], capture_output=True,
                          text=True).stdout.strip() or f'{MAPS}/{lib}.lnx.map'
LIB = dict(togl='libtogl', shaderapidx9='shaderapidx9', dbg='stdshader_dbg', dx9='stdshader_dx9')


class Mod:
    def __init__(self, lib):
        self.elf = ELFFile(open(f'{BIN}/{lib}.so', 'rb'))
        self.secs = [s for s in self.elf.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
        self.got = self.elf.get_section_by_name('.got.plt')['sh_addr']
        self.names, self.sizes = {}, {}
        for line in open(mapfile(lib)):
            p = line.split('\t')
            if len(p) >= 3 and p[0].startswith('0x'):
                self.names[int(p[0], 16)] = p[1]
                self.sizes[int(p[0], 16)] = int(p[2])
        dsym = self.elf.get_section_by_name('.dynsym')
        for s in dsym.iter_symbols():
            if s['st_value'] and s['st_info']['type'] in ('STT_FUNC', 'STT_OBJECT'):
                self.names.setdefault(s['st_value'], s.name)
                self.sizes.setdefault(s['st_value'], s['st_size'])
        self.fde = {}
        for e in self.elf.get_dwarf_info().EH_CFI_entries():
            h = getattr(e, 'header', None)
            if h is not None and 'initial_location' in h:
                self.fde[h['initial_location']] = h['address_range']
        self.slot = {}
        for sec in self.elf.iter_sections():
            if isinstance(sec, RelocationSection):
                st = self.elf.get_section(sec['sh_link'])
                for r in sec.iter_relocations():
                    if r['r_info_sym']:
                        self.slot[r['r_offset']] = st.get_symbol(r['r_info_sym']).name
        plt = self.elf.get_section_by_name('.plt')
        self.plt = {}
        if plt:
            cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
            for i in cs.disasm(plt.data(), plt['sh_addr']):
                m = re.match(r'dword ptr \[ebx \+ (0x[0-9a-f]+)\]', i.op_str)
                if i.mnemonic == 'jmp' and m:
                    self.plt[(i.address & ~15)] = self.slot.get(self.got + int(m.group(1), 16))

    def read(self, a, n):
        for s in self.secs:
            if s['sh_addr'] <= a < s['sh_addr'] + s['sh_size']:
                return s.data()[a - s['sh_addr']:a - s['sh_addr'] + n]
        return b''

    def describe(self, a):
        if a in self.names:
            return self.names[a]
        if a in self.slot:
            return 'GOT:' + self.slot[a]
        b = self.read(a, 120)
        if b and b'\0' in b:
            s = b[:b.index(b'\0')]
            if s and all(32 <= c < 127 or c in (9, 10) for c in s):
                return repr(s.decode())
        return None


def demangle(names):
    out = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout
    return dict(zip(names, out.split('\n')))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('pat')
    ap.add_argument('--max', type=int, default=1)
    ap.add_argument('--calls', action='store_true')
    a = ap.parse_args()
    M = Mod(LIB[a.m])
    if a.pat.startswith('0x'):
        hits = [int(a.pat, 16)]
    else:
        rx = re.compile(a.pat)
        dm = demangle(list(M.names.values()))
        hits = sorted(ad for ad, n in M.names.items() if rx.search(n) or rx.search(dm.get(n, '')))[:a.max]
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for ad in hits:
        size = M.fde.get(ad) or M.sizes.get(ad, 4096)
        print(f"== {ad:#x} {M.names.get(ad)} size={size}")
        pend = []
        for i in cs.disasm(M.read(ad, size), ad):
            note = ''
            m = re.search(r'\[ebx ([+-]) (0x[0-9a-f]+)\]', i.op_str)
            if m:
                t = (M.got + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)) & 0xffffffff
                note = M.describe(t) or f'@{t:#x}'
            if i.mnemonic == 'call' and i.op_str.startswith('0x'):
                t = int(i.op_str, 16)
                note = M.names.get(t) or M.plt.get(t & ~15) or ''
            if a.calls:
                if note and i.mnemonic != 'call':
                    pend.append(note)
                if i.mnemonic == 'call':
                    print(f"  call {note or i.op_str}  args~ {pend}")
                    pend = []
            else:
                print(f"  {i.address:#08x} {i.mnemonic:6} {i.op_str:40} {('; ' + note) if note else ''}")


if __name__ == '__main__':
    main()
