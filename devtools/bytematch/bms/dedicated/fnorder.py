#!/usr/bin/env python3
"""How well does the .text function order of compiled objects follow retail?

usage: fnorder.py <retail.so> <obj.o> [...]
For each object: the functions (by name) that also exist once in retail, ordered by object offset
(.text only), and the fraction of consecutive pairs that are in increasing retail address order.
"""
import sys, os
from elftools.elf.elffile import ELFFile

retail = sys.argv[1]
ra = {}
e = ELFFile(open(retail, 'rb'))
for s in e.get_section_by_name('.symtab').iter_symbols():
    if s['st_info']['type'] == 'STT_FUNC' and s['st_size']:
        ra.setdefault(s.name, set()).add(s['st_value'])
tot_ok = tot = 0
for o in sys.argv[2:]:
    oe = ELFFile(open(o, 'rb'))
    text = next(i for i, s in enumerate(oe.iter_sections()) if s.name == '.text')
    fs = sorted((s['st_value'], s.name) for s in oe.get_section_by_name('.symtab').iter_symbols()
                if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] == text and s['st_size']
                and len(ra.get(s.name, ())) == 1)
    addrs = [next(iter(ra[n])) for _, n in fs]
    ok = sum(1 for a, b in zip(addrs, addrs[1:]) if b > a)
    n = max(len(addrs) - 1, 0)
    tot_ok += ok; tot += n
    print(f"{os.path.basename(o):28} {ok:4}/{n:4} in order")
print(f"{'total':28} {tot_ok:4}/{tot:4} ({100.0 * tot_ok / max(tot, 1):.1f}%)")
