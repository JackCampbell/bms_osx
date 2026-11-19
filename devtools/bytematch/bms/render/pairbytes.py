#!/usr/bin/env python3
"""Propose name-map corrections: pair the functions of one object with retail functions in an address
range by identical bytes (functions without relocations only), keeping pairs that are unique on both
sides. Prints `ADDR NAME` lines for maps/<lib>.fix plus the current map name each one replaces.

usage: pairbytes.py -m <togl|shaderapidx9|dbg|dx9> <obj.o> <lo> <hi> [--max-size N]
"""
import sys, os, argparse, collections, subprocess
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

HERE = os.path.dirname(os.path.abspath(__file__))
BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
LIB = dict(togl='libtogl', shaderapidx9='shaderapidx9', dbg='stdshader_dbg', dx9='stdshader_dx9')

ap = argparse.ArgumentParser()
ap.add_argument('-m', required=True); ap.add_argument('obj')
ap.add_argument('lo', type=lambda x: int(x, 0)); ap.add_argument('hi', type=lambda x: int(x, 0))
ap.add_argument('--max-size', type=int, default=64)
a = ap.parse_args()
lib = LIB[a.m]

elf = ELFFile(open(a.obj, 'rb'))
relocated = collections.defaultdict(list)
for s in elf.iter_sections():
    if isinstance(s, RelocationSection):
        relocated[s['sh_info']] += [r['r_offset'] for r in s.iter_relocations()]
ours = collections.defaultdict(list)
for sym in elf.get_section_by_name('.symtab').iter_symbols():
    if sym['st_info']['type'] != 'STT_FUNC' or not sym['st_size'] or sym['st_size'] > a.max_size:
        continue
    sec, lo = sym['st_shndx'], sym['st_value']
    if any(lo <= o < lo + sym['st_size'] for o in relocated[sec]):
        continue
    ours[elf.get_section(sec).data()[lo:lo + sym['st_size']]].append(sym.name)

so = ELFFile(open(f'{BIN}/{lib}.so', 'rb'))
text = so.get_section_by_name('.text')
data, base = text.data(), text['sh_addr']
fde = {}
for e in so.get_dwarf_info().EH_CFI_entries():
    h = getattr(e, 'header', None)
    if h is not None and 'initial_location' in h:
        fde[h['initial_location']] = h['address_range']
retail = collections.defaultdict(list)
for ad, sz in fde.items():
    if a.lo <= ad < a.hi and sz <= a.max_size:
        retail[data[ad - base:ad - base + sz]].append(ad)

m = subprocess.run([os.path.join(HERE, 'maps', 'merged.sh'), lib], capture_output=True, text=True).stdout.strip()
names = {int(l.split('\t')[0], 16): l.split('\t')[1] for l in open(m) if not l.startswith('#')}
for code, addrs in sorted(retail.items(), key=lambda kv: kv[1][0]):
    if len(addrs) == 1 and len(ours.get(code, [])) == 1:
        n = ours[code][0]
        if names.get(addrs[0]) != n:
            print(f'{addrs[0]:#x} {n}\t# was {names.get(addrs[0], "unnamed")}')
