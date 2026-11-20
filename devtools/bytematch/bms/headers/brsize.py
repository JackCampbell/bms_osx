#!/usr/bin/env python3
"""Compare branch encodings of one function, ours (.o) vs retail (.so).
usage: brsize.py <retail.so> <obj.o> <symbol>   (needs capstone + pyelftools)"""
import sys
from elftools.elf.elffile import ELFFile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

def func(path, name):
    f = ELFFile(open(path, 'rb'))
    for secname in ('.symtab', '.dynsym'):
        st = f.get_section_by_name(secname)
        if not st: continue
        for s in st.iter_symbols():
            if s.name == name and s['st_size']:
                sec = f.get_section(s['st_shndx'])
                off = s['st_value'] - (sec['sh_addr'] if f['e_type'] != 'ET_REL' else 0)
                return sec.data()[off:off + s['st_size']], s['st_value']
    raise SystemExit('no symbol %s in %s' % (name, path))

md = Cs(CS_ARCH_X86, CS_MODE_32)
r, ra = func(sys.argv[1], sys.argv[3]); o, oa = func(sys.argv[2], sys.argv[3])
def branches(b):
    out = []
    for i in md.disasm(b, 0):
        if i.mnemonic.startswith('j'):
            out.append((i.address, i.mnemonic, i.size, i.op_str))
    return out
rb, ob = branches(r), branches(o)
print('%s ours %d B retail %d B, %d/%d branches' % (sys.argv[3], len(o), len(r), len(ob), len(rb)))
for k, (x, y) in enumerate(zip(ob, rb)):
    if x[1] != y[1] or x[2] != y[2]:
        tgt_o = int(x[3], 16) - x[0] if x[3].startswith('0x') else None
        tgt_r = int(y[3], 16) - y[0] if y[3].startswith('0x') else None
        print('  #%d ours +0x%x %s %dB (disp %s)   retail +0x%x %s %dB (disp %s)' % (
            k, x[0], x[1], x[2], tgt_o, y[0], y[1], y[2], tgt_r))
