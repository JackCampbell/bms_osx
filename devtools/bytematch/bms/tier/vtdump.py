#!/usr/bin/env python3
"""Dump vtables from a retail i386 .so (or an object file) by symbol name.

usage: vtdump.py <file.so|file.o> <regex on mangled _ZTV name> [-n max_slots]

Retail: slots come from R_386_RELATIVE (value stored in place) or R_386_32/GLOB_DAT
(symbol) relocations; addresses are resolved through .symtab. Objects: slots are the
relocation symbols of the vtable's section. Stops at the symbol size.
"""
import sys, re, bisect, struct, argparse
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('file'); ap.add_argument('pat'); ap.add_argument('-n', type=int, default=200)
    a = ap.parse_args()
    e = ELFFile(open(a.file, 'rb'))
    pat = re.compile(a.pat)
    symtab = e.get_section_by_name('.symtab') or e.get_section_by_name('.dynsym')
    syms = list(symtab.iter_symbols())
    is_obj = e['e_type'] == 'ET_REL'
    funcs = sorted((s['st_value'], s.name) for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_value'])
    faddr = [f[0] for f in funcs]
    for vt in syms:
        if not vt.name.startswith('_ZTV') or not pat.search(vt.name) or not vt['st_size']:
            continue
        print(f"== {vt.name} size={vt['st_size']}")
        if is_obj:
            secidx = vt['st_shndx']
            rel = {}
            for rs in e.iter_sections():
                if isinstance(rs, RelocationSection) and rs['sh_info'] == secidx:
                    st = e.get_section(rs['sh_link'])
                    for r in rs.iter_relocations():
                        rel[r['r_offset']] = st.get_symbol(r['r_info_sym']).name
            for i in range(0, min(vt['st_size'], a.n * 4), 4):
                print(f"  [{i // 4 - 2:3d}] {rel.get(vt['st_value'] + i, '0')}")
            continue
        relmap = {}
        dynsym = e.get_section_by_name('.dynsym')
        for rs in e.iter_sections():
            if isinstance(rs, RelocationSection):
                for r in rs.iter_relocations():
                    relmap[r['r_offset']] = (r['r_info_type'], dynsym.get_symbol(r['r_info_sym']).name if r['r_info_sym'] else None)
        base = vt['st_value']
        sec = next(s for s in e.iter_sections() if s['sh_addr'] <= base < s['sh_addr'] + s['sh_size'])
        data = sec.data()[base - sec['sh_addr']:base - sec['sh_addr'] + vt['st_size']]
        for i in range(0, min(len(data), a.n * 4), 4):
            v = struct.unpack_from('<I', data, i)[0]
            t = relmap.get(base + i)
            if t and t[1]:
                name = t[1]
            else:
                j = bisect.bisect_right(faddr, v) - 1
                name = funcs[j][1] if j >= 0 and funcs[j][0] == v else hex(v)
            print(f"  [{i // 4 - 2:3d}] {name}")


if __name__ == '__main__':
    main()
