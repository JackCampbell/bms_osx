#!/usr/bin/env python3
"""Slot names of our compiled vtables (_ZTV* in .o files, from relocations).

usage: objvt.py --index OBJDIR...      writes the cache (CACHE below)
       objvt.py CLASS                   prints our slots for CLASS from the cache
"""
import json, os, subprocess, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

CACHE = '/Volumes/Storage/sco/bms-survey/ccl-npc-weapons-scratch/objvt.json'


def vtables(path):
    out = {}
    with open(path, 'rb') as f:
        e = ELFFile(f)
        symtab = e.get_section_by_name('.symtab')
        if not symtab:
            return out
        syms = list(symtab.iter_symbols())
        vts = [s for s in syms if s.name.startswith('_ZTV') and s['st_size'] and isinstance(s['st_shndx'], int)]
        if not vts:
            return out
        rels = {}
        for s in e.iter_sections():
            if isinstance(s, RelocationSection):
                rels.setdefault(s['sh_info'], []).extend((r['r_offset'], syms[r['r_info_sym']].name) for r in s.iter_relocations())
        for v in vts:
            rs = dict(rels.get(v['st_shndx'], []))
            n = v['st_size'] // 4
            out[v.name] = [rs.get(v['st_value'] + 4 * i, '') for i in range(n)]
    return out


def main():
    if sys.argv[1] == '--index':
        allv = {}
        for d in sys.argv[2:]:
            for fn in sorted(os.listdir(d)):
                if fn.endswith('.o'):
                    for k, v in vtables(os.path.join(d, fn)).items():
                        allv.setdefault(k, v)
        json.dump(allv, open(CACHE, 'w'))
        print(len(allv), 'vtables')
        return
    allv = json.load(open(CACHE))
    cls = sys.argv[1]
    k = '_ZTV%d%s' % (len(cls), cls)
    v = allv.get(k)
    if not v:
        sys.exit('not found')
    d = subprocess.run(['c++filt'], input='\n'.join(v), capture_output=True, text=True).stdout.split('\n')
    for i, s in enumerate(d[:len(v)]):
        print(i, s)


if __name__ == '__main__':
    main()
