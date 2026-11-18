#!/usr/bin/env python3
"""Retail-side coverage: distinct retail vphysics_srv.so functions (and bytes) that some object
function matches exactly, over all given fnmatch_named.py result files.

usage: coverage.py <retail.so> <res.json> [...]
"""
import sys, json
from elftools.elf.elffile import ELFFile

e = ELFFile(open(sys.argv[1], 'rb'))
text = e.get_section_by_name('.text')
lo, hi = text['sh_addr'], text['sh_addr'] + text['sh_size']
size = {}
for s in e.get_section_by_name('.symtab').iter_symbols():
    if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and lo <= s['st_value'] < hi:
        size[s['st_value']] = s['st_size']
ex = set()
for p in sys.argv[2:]:
    for f in json.load(open(p)):
        if f['status'] == 'exact':
            ex.add(int(f['retail'], 16))
tb = sum(size.values())
mb = sum(size.get(a, 0) for a in ex)
print(f'retail functions {len(size)} ({tb} bytes); exact {len(ex)} ({100 * len(ex) / len(size):.1f}%), '
      f'bytes {mb} ({100 * mb / tb:.1f}%)')
