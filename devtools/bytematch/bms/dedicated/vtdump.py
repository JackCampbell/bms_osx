#!/usr/bin/env python3
"""Dump vtables of a retail i386 .so (named _srv module, or a map for function names).

usage: vtdump.py <retail.so> <class-regex> [--map file]
Words are resolved through .symtab functions/objects (REL relocations keep targets in place).
"""
import sys, re, struct, subprocess, argparse
from elftools.elf.elffile import ELFFile

ap = argparse.ArgumentParser()
ap.add_argument('so')
ap.add_argument('pat')
ap.add_argument('--map')
a = ap.parse_args()
f = open(a.so, 'rb')
e = ELFFile(f)
segs = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] == 'SHT_PROGBITS']
names, vts = {}, []
for tn in ('.symtab', '.dynsym'):
    t = e.get_section_by_name(tn)
    if t is None:
        continue
    for s in t.iter_symbols():
        if s['st_info']['type'] == 'STT_FUNC' and s['st_value']:
            names.setdefault(s['st_value'], s.name)
        if s['st_info']['type'] == 'STT_OBJECT' and s.name.startswith('_ZTV') and s['st_size']:
            vts.append((s.name, s['st_value'], s['st_size']))
        elif s['st_info']['type'] == 'STT_OBJECT' and s['st_value']:
            names.setdefault(s['st_value'], s.name)
if a.map:
    for line in open(a.map):
        if line.startswith('0x'):
            p = line.split()
            names.setdefault(int(p[0], 16), p[1])


def word(addr):
    for b, d in segs:
        if b <= addr < b + len(d):
            return struct.unpack_from('<I', d, addr - b)[0]


def dm(ss):
    return subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(ss), capture_output=True,
                          text=True).stdout.split('\n')


pat = re.compile(a.pat)
for (n, addr, size), d in zip(vts, dm([v[0] for v in vts])):
    if not pat.search(d):
        continue
    print(f"== {d} @ {addr:#x} ({size // 4} words)")
    ws = [word(addr + 4 * i) for i in range(size // 4)]
    for i, (w, dn) in enumerate(zip(ws, dm([names.get(w, '') for w in ws]))):
        print(f"  [{i:3}] {w:#010x} {dn[:140]}")
