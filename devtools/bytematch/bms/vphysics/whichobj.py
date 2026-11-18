#!/usr/bin/env python3
"""Guess which of our objects a retail address belongs to, from neighbouring retail symbols
that are defined (strong, non-COMDAT) in exactly one of our objects.

usage: whichobj.py <retail.so> <objdir> [...] -- <hexaddr|symbol> [...]
"""
import sys, glob, bisect
from elftools.elf.elffile import ELFFile

i = sys.argv.index('--')
so, dirs, qs = sys.argv[1], sys.argv[2:i], sys.argv[i + 1:]
owner = {}
for d in dirs:
    for p in glob.glob(d + '/*.o'):
        e = ELFFile(open(p, 'rb'))
        secs = list(e.iter_sections())
        for s in e.get_section_by_name('.symtab').iter_symbols():
            if s['st_info']['type'] != 'STT_FUNC' or s['st_shndx'] == 'SHN_UNDEF' or not s['st_size']:
                continue
            if s['st_info']['bind'] == 'STB_WEAK' or secs[s['st_shndx']].name != '.text':
                continue
            owner.setdefault(s.name, set()).add(p.split('/')[-1])
e = ELFFile(open(so, 'rb'))
rs = sorted((s['st_value'], s.name) for s in e.get_section_by_name('.symtab').iter_symbols()
            if s['st_info']['type'] == 'STT_FUNC' and s['st_size'])
addrs = [a for a, _ in rs]
byname = {n: a for a, n in rs}
for q in qs:
    a = byname[q] if q in byname else int(q, 16)
    k = bisect.bisect_left(addrs, a)
    before = next((owner[n] for _, n in reversed(rs[:k]) if len(owner.get(n, ())) == 1), None)
    after = next((owner[n] for _, n in rs[k + 1:] if len(owner.get(n, ())) == 1), None)
    print(q, hex(a), 'between', before, after)
