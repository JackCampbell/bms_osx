#!/usr/bin/env python3
"""Slots of a vtable defined in one of our objects, by relocation target.

usage: objvt.py <obj.o> <vtable symbol, e.g. _ZTVN4vgui5PanelE> [slot ...]
Slot 0 is the first function pointer after offset-to-top/typeinfo (and vbase offsets).
"""
import sys, subprocess
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
path, sym = sys.argv[1], sys.argv[2]
want = [int(x) for x in sys.argv[3:]]
e = ELFFile(open(path, 'rb'))
syms = list(e.get_section_by_name('.symtab').iter_symbols())
s = [x for x in syms if x.name == sym][0]
rel = [r for r in e.iter_sections() if isinstance(r, RelocationSection) and r['sh_info'] == s['st_shndx']][0]
ent = {}
for r in rel.iter_relocations():
    off = r['r_offset'] - s['st_value']
    if 0 <= off < s['st_size']:
        ent[off // 4] = syms[r['r_info_sym']].name
ti = min(k for k, v in ent.items() if v.startswith('_ZTI'))
names = [ent.get(i, '') for i in range(ti + 1, max(ent) + 1)]
# stop at the next typeinfo (secondary vtable)
for i, n in enumerate(names):
    if n.startswith('_ZTI'):
        names = names[:i - 1]
        break
dm = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
for i, n in enumerate(dm[:len(names)]):
    if not want or i in want:
        print('%4d  %s' % (i, n))
