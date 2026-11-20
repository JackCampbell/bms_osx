#!/usr/bin/env python3
"""Annotated disassembly of a retail function: [ebx+X] operands resolved against .got.plt
(strings, symbols), call targets named from the _srv symbol map.
usage: rdis.py <retail.so> <addr|symbol-regex> [size]
"""
import re
import sys

from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from elftools.elf.elffile import ELFFile

so = sys.argv[1]
f = open(so, 'rb')
elf = ELFFile(f)
data = open(so, 'rb').read()
secs = [(s['sh_addr'], s['sh_size'], s['sh_offset'], s.name) for s in elf.iter_sections() if s['sh_addr']]
gotplt = elf.get_section_by_name('.got.plt')['sh_addr']

syms = {}
byname = []
mapf = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/srv/%s.full.map' % so.rsplit('/', 1)[1].split('.so')[0]
try:
    for line in open(mapf):
        if line.startswith('#'):
            continue
        p = line.rstrip('\n').split('\t')
        a = int(p[0], 16)
        syms[a] = p[3] or p[1]
        byname.append((a, int(p[2]), p[1], p[3]))
except OSError:
    pass
# PLT entries: name them from .rel.plt
plt = elf.get_section_by_name('.plt')
relplt = elf.get_section_by_name('.rel.plt')
if plt and relplt:
    dsym = elf.get_section(relplt['sh_link'])
    for i, r in enumerate(relplt.iter_relocations()):
        syms[plt['sh_addr'] + 16 * (i + 1)] = dsym.get_symbol(r['r_info_sym']).name + '@plt'


def rd(addr, n):
    for a, s, o, nm in secs:
        if a <= addr < a + s and nm != '.bss':
            return data[o + addr - a:o + addr - a + n]
    return None


def cstr(addr):
    b = rd(addr, 200)
    if not b:
        return None
    e = b.find(b'\0')
    if e < 1:
        return None
    s = b[:e]
    if all(32 <= c < 127 or c in (9, 10) for c in s):
        return s.decode()
    return None


arg = sys.argv[2]
if re.fullmatch(r'0x[0-9a-fA-F]+', arg):
    start = int(arg, 16)
    size = int(sys.argv[3]) if len(sys.argv) > 3 else next((s for a, s, *_ in byname if a == start), 256)
else:
    pat = re.compile(arg)
    m = [x for x in byname if pat.search(x[2]) or pat.search(x[3])]
    start, size = m[0][0], m[0][1]
    print('# %s' % m[0][3])
md = Cs(CS_ARCH_X86, CS_MODE_32)
for ins in md.disasm(rd(start, size), start):
    note = ''
    for mm in re.finditer(r'\[ebx ([+-]) (0x[0-9a-f]+)\]', ins.op_str):
        a = gotplt + (int(mm.group(2), 16) * (1 if mm.group(1) == '+' else -1))
        s = cstr(a)
        if s is not None:
            note = repr(s)
        elif a in syms:
            note = syms[a]
        else:
            note = hex(a)
    if ins.mnemonic in ('call', 'jmp') and ins.op_str.startswith('0x'):
        t = int(ins.op_str, 16)
        if t in syms:
            note = syms[t]
    print('%x: %-6s %-40s %s' % (ins.address, ins.mnemonic, ins.op_str, note))
