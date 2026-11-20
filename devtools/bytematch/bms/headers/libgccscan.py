#!/usr/bin/env python3
"""Which toolchain's static libgcc pieces a linked module contains (i386 vs amd64 scout image).

usage: libgccscan.py <dir with extracted .o members, one subdir per toolchain> <module.so> ...
  e.g. libgcc/members/{i386,a64}/{libgcc_eh,libgcc,crtbeginS}/*.o
For each function of each toolchain's objects, relocated bytes are masked and the pattern is
searched in the module's executable segment. Functions whose masked bytes are the same in both
toolchains are not counted (they can't tell the images apart).
"""
import glob
import os
import re
import sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection


def patterns(obj):
    f = ELFFile(open(obj, 'rb'))
    relocs = {}
    for s in f.iter_sections():
        if isinstance(s, RelocationSection):
            tgt = s['sh_info']
            for r in s.iter_relocations():
                relocs.setdefault(tgt, set()).update(range(r['r_offset'], r['r_offset'] + 4))
    st = f.get_section_by_name('.symtab')
    out = {}
    for sym in st.iter_symbols():
        if sym['st_info']['type'] != 'STT_FUNC' or not sym['st_size'] or not isinstance(sym['st_shndx'], int):
            continue
        sec = f.get_section(sym['st_shndx'])
        d = sec.data()
        lo, n = sym['st_value'], sym['st_size']
        mask = relocs.get(sym['st_shndx'], set())
        pat = b''.join(b'.' if (lo + k) in mask else re.escape(d[lo + k:lo + k + 1]) for k in range(n))
        name = re.sub(r'\.\d+$', '', sym.name)
        out[(os.path.basename(os.path.dirname(obj)), os.path.basename(obj), name)] = pat
    return out


def text(path):
    f = ELFFile(open(path, 'rb'))
    raw = open(path, 'rb').read()
    for s in f.iter_segments():
        if s['p_type'] == 'PT_LOAD' and s['p_flags'] & 1:
            return raw[s['p_offset']:s['p_offset'] + s['p_filesz']]
    return b''


def main():
    root = sys.argv[1]
    tcs = sorted(d for d in os.listdir(root) if os.path.isdir(os.path.join(root, d)))
    pats = {tc: {} for tc in tcs}
    for tc in tcs:
        for o in glob.glob(os.path.join(root, tc, '*', '*.o')):
            pats[tc].update(patterns(o))
    keys = set.intersection(*(set(p) for p in pats.values()))
    disc = sorted(k for k in keys if len({pats[tc][k] for tc in tcs}) > 1)
    print('functions in all toolchains %d, differing %d' % (len(keys), len(disc)))
    for mod in sys.argv[2:]:
        t = text(mod)
        hits = {tc: [] for tc in tcs}
        for k in disc:
            for tc in tcs:
                if re.search(pats[tc][k], t, re.S):
                    hits[tc].append(k)
        print('%-40s ' % os.path.basename(mod) + '  '.join('%s %d' % (tc, len(hits[tc])) for tc in tcs)
              + '   e.g. ' + ', '.join(sorted({k[2] for tc in tcs for k in hits[tc]})[:6]))


if __name__ == '__main__':
    main()
