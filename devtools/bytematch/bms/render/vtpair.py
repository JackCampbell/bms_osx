#!/usr/bin/env python3
"""Name retail functions by vtable slot: our object's vtable relocations against the layouts lane's
retail vtable scan, table by table.

usage: vtpair.py -m <togl|shaderapidx9|dbg|dx9> <result json> <obj.o> <class> [--all]
Prints `ADDR NAME\t# slot, ours/retail size, old status` for slots whose function our json row has
no retail address for (--all: every slot whose retail address differs from the row's). Slots
where the two tables disagree in length are reported, and pairing stops at the shorter table.
"""
import sys, json, argparse, collections
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
LAY = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail'
LIB = dict(togl='libtogl', shaderapidx9='shaderapidx9', dbg='stdshader_dbg', dx9='stdshader_dx9')

ap = argparse.ArgumentParser()
ap.add_argument('-m', required=True); ap.add_argument('json'); ap.add_argument('obj'); ap.add_argument('cls')
ap.add_argument('--all', action='store_true')
a = ap.parse_args()

so = ELFFile(open(f'{BIN}/{LIB[a.m]}.so', 'rb'))
fde = {}
for e in so.get_dwarf_info().EH_CFI_entries():
    h = getattr(e, 'header', None)
    if h is not None and 'initial_location' in h:
        fde[h['initial_location']] = h['address_range']
retail = json.load(open(f'{LAY}/{LIB[a.m]}.json'))['classes'][a.cls]['tables']

elf = ELFFile(open(a.obj, 'rb'))
symtab = elf.get_section_by_name('.symtab')
mangled = f'_ZTV{len(a.cls)}{a.cls}'
vt = next(s for s in symtab.iter_symbols() if s.name == mangled)
sec = elf.get_section(vt['st_shndx'])
relocs = {}
for rs in elf.iter_sections():
    if isinstance(rs, RelocationSection) and rs['sh_info'] == vt['st_shndx']:
        for r in rs.iter_relocations():
            relocs[r['r_offset']] = symtab.get_symbol(r['r_info_sym']).name
sizes = {s.name: s['st_size'] for s in symtab.iter_symbols() if s['st_info']['type'] == 'STT_FUNC'}

# split our vtable into tables: each starts with offset-to-top (no reloc) + typeinfo (reloc to _ZTI)
lo, hi = vt['st_value'], vt['st_value'] + vt['st_size']
tables, cur = [], None
for off in range(lo, hi, 4):
    n = relocs.get(off)
    if n and n.startswith('_ZTI'):
        cur = []; tables.append(cur)
    elif relocs.get(off + 4, '').startswith('_ZTI'):
        continue
    elif cur is not None:
        cur.append(n)

rows = {}
for r in json.load(open(a.json)):
    rows[r['name']] = r
n = 0
for ti, (ours, rt) in enumerate(zip(tables, retail)):
    ra = rt['addrs'] if isinstance(rt, dict) else rt
    while ours and ours[-1] is None:
        ours.pop()
    if len(ours) != len(ra):
        print(f'# table {ti}: ours {len(ours)} slots, retail {len(ra)}', file=sys.stderr)
    for si, (name, x) in enumerate(zip(ours, ra)):
        if not name or not x or name == '__cxa_pure_virtual':
            continue
        x = int(x, 16) if isinstance(x, str) else x
        r = rows.get(name)
        if r is None:
            continue
        have = int(r['retail'], 16) if r['retail'] else None
        if have == x or (have is not None and not a.all):
            continue
        print(f'{x:#x} {name}\t# t{ti} s{si}, ours {sizes.get(name)} retail {fde.get(x)}, was {r["status"]} {r["retail"]}')
        n += 1
print(f'# {n} slots', file=sys.stderr)
