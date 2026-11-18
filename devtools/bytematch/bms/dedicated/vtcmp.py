#!/usr/bin/env python3
"""Compare a vtable of a compiled object (from its relocations) with the retail one (by name).

usage: vtcmp.py <retail.so> <obj.o> <_ZTV symbol>
Slots are aligned by index; '*' marks a different target name.
"""
import sys, struct, subprocess
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

retail, obj, sym = sys.argv[1:4]


def dm(ss):
    return subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(ss), capture_output=True,
                          text=True).stdout.split('\n')


def ours():
    e = ELFFile(open(obj, 'rb'))
    st = e.get_section_by_name('.symtab')
    s = next(x for x in st.iter_symbols() if x.name == sym)
    n = s['st_size'] // 4
    out = [''] * n
    for rs in e.iter_sections():
        if isinstance(rs, RelocationSection) and rs['sh_info'] == s['st_shndx']:
            for r in rs.iter_relocations():
                off = r['r_offset'] - s['st_value']
                if 0 <= off < n * 4:
                    out[off // 4] = st.get_symbol(r['r_info_sym']).name
    return out


def theirs():
    e = ELFFile(open(retail, 'rb'))
    segs = [(x['sh_addr'], x.data()) for x in e.iter_sections() if x['sh_addr'] and x['sh_type'] == 'SHT_PROGBITS']
    names, vt = {}, None
    for x in e.get_section_by_name('.symtab').iter_symbols():
        if x['st_info']['type'] in ('STT_FUNC', 'STT_OBJECT') and x['st_value']:
            names.setdefault(x['st_value'], x.name)
        if x.name == sym:
            vt = (x['st_value'], x['st_size'])
    out = []
    for i in range(vt[1] // 4):
        a = vt[0] + 4 * i
        for b, d in segs:
            if b <= a < b + len(d):
                out.append(names.get(struct.unpack_from('<I', d, a - b)[0], ''))
    return out


o, t = ours(), theirs()
do, dt = dm(o), dm(t)
for i in range(max(len(o), len(t))):
    a = do[i] if i < len(o) else '-'
    b = dt[i] if i < len(t) else '-'
    mark = ' ' if (o[i] if i < len(o) else None) == (t[i] if i < len(t) else None) else '*'
    print(f"{mark}[{i:3}] {a[:75]:75} | {b[:75]}")
