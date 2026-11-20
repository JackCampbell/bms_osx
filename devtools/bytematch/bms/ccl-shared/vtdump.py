#!/usr/bin/env python3
"""Print the primary vtable of a class from a compiled object, one slot per line.

usage: vtdump.py <obj.o> <class> [slot ...]
"""
import subprocess, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection


def main():
    obj, cls = sys.argv[1], sys.argv[2]
    want = {int(s) for s in sys.argv[3:]}
    name = '_ZTV%d%s' % (len(cls), cls)
    with open(obj, 'rb') as f:
        e = ELFFile(f)
        st = e.get_section_by_name('.symtab')
        sym = next(s for s in st.iter_symbols() if s.name == name)
        sec = e.get_section(sym['st_shndx'])
        rel = next(s for s in e.iter_sections() if isinstance(s, RelocationSection)
                   and e.get_section(s['sh_info']).name == sec.name)
        off = {r['r_offset']: st.get_symbol(r['r_info_sym']).name for r in rel.iter_relocations()}
        base = sym['st_value'] + 8
        names = []
        i = 0
        while base + 4 * i in off:
            names.append(off[base + 4 * i])
            i += 1
    dem = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    for i, n in enumerate(dem[:len(names)]):
        if not want or i in want:
            print(i, n)


if __name__ == '__main__':
    main()
