#!/usr/bin/env python3
"""Print the vtable slots of a class as compiled in one of our objects.

usage: vt.py <obj.o> <class-regex> [slot ...]   slot index, offset, demangled target per table
"""
import re, subprocess, sys

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection


def demangle(names):
    out = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout
    return out.splitlines()


def main():
    obj, rx = sys.argv[1], re.compile(sys.argv[2])
    want = {int(s) for s in sys.argv[3:]}
    with open(obj, 'rb') as fh:
        e = ELFFile(fh)
        symtab = e.get_section_by_name('.symtab')
        syms = list(symtab.iter_symbols())
        vts = [s for s in syms if s.name.startswith('_ZTV') and s['st_size']]
        for vt in vts:
            cls = demangle([vt.name])[0].replace('vtable for ', '')
            if not rx.search(cls):
                continue
            sec = e.get_section(vt['st_shndx'])
            relsec = next((r for r in e.iter_sections() if isinstance(r, RelocationSection)
                           and r['sh_info'] == vt['st_shndx']), None)
            relocs = {}
            for r in relsec.iter_relocations():
                relocs[r['r_offset']] = syms[r['r_info_sym']].name
            base, size = vt['st_value'], vt['st_size']
            data = sec.data()
            print('== %s (%d bytes)' % (cls, size))
            off, table, slot = base, -1, 0
            names = []
            while off < base + size:
                tgt = relocs.get(off)
                names.append((off, tgt, int.from_bytes(data[off:off + 4], 'little', signed=True)))
                off += 4
            dem = demangle([n[1] or '' for n in names])
            i = 0
            while i < len(names):
                off, tgt, val = names[i]
                # offset_to_top then typeinfo starts a table
                if tgt is None and i + 1 < len(names) and (names[i + 1][1] or '').startswith('_ZTI'):
                    table += 1
                    print('  -- table %d offset_to_top=%d' % (table, val))
                    slot = 0
                    i += 2
                    continue
                if not want or slot in want:
                    print('  %4d +0x%03x %s' % (slot, slot * 4, dem[i] if tgt else '0x%x' % val))
                slot += 1
                i += 1


if __name__ == '__main__':
    main()
