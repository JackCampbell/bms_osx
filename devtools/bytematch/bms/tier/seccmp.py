#!/usr/bin/env python3
"""Compare every non-debug section (contents and relocations) of same-named objects in two dirs.
usage: seccmp.py <dir A> <dir B>   -> one line per object that differs, then a summary."""
import os, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection


def sections(path):
    out = {}
    with open(path, 'rb') as f:
        elf = ELFFile(f)
        syms = elf.get_section_by_name('.symtab')
        for s in elf.iter_sections():
            n = s.name
            if n.startswith('.debug') or n.startswith('.rel.debug') or n in ('.symtab', '.strtab', '.shstrtab', '.comment'):
                continue
            if isinstance(s, RelocationSection):
                rel = []
                for r in s.iter_relocations():
                    sym = syms.get_symbol(r['r_info_sym'])
                    name = sym.name or elf.get_section(sym['st_shndx']).name if sym['st_shndx'] not in ('SHN_UNDEF', 'SHN_ABS') else sym.name
                    rel.append((r['r_offset'], r['r_info_type'], name))
                out[n] = tuple(rel)
            elif s['sh_type'] != 'SHT_NOBITS':
                out[n] = s.data()
            else:
                out[n] = ('nobits', s['sh_size'])
        # defined function/object symbols with value and size
        out['<syms>'] = tuple(sorted((x.name, x['st_value'], x['st_size'], x['st_info']['type'])
                                     for x in syms.iter_symbols()
                                     if x['st_info']['type'] in ('STT_FUNC', 'STT_OBJECT') and x.name))
    return out


a, b = sys.argv[1:3]
same = diff = 0
for o in sorted(os.listdir(a)):
    if not o.endswith('.o') or not os.path.exists(os.path.join(b, o)):
        continue
    sa, sb = sections(os.path.join(a, o)), sections(os.path.join(b, o))
    bad = sorted(k for k in set(sa) | set(sb) if sa.get(k) != sb.get(k))
    if bad:
        diff += 1
        print(f'{o}: {" ".join(bad)}')
    else:
        same += 1
print(f'{same} identical, {diff} differ (non-debug sections, relocations, symbols)')
