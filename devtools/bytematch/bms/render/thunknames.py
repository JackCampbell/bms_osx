#!/usr/bin/env python3
"""Name retail this-adjusting thunks from their jump targets.

usage: thunknames.py -m <togl|shaderapidx9|dbg|dx9> <render.sh/tu.sh result json>
A GCC non-virtual thunk is `sub $N, 4(%esp)` (or `add $-N`) then `jmp target`. Its jump displacement depends
on layout, so pairbytes.py/pairorder.py never pair it. For every retail function that no json row claims
and has that shape, the target's map name gives `_ZThn<N>_<target without _Z>`; the line is printed for
maps/<lib>.fix when the json lists a function of ours with that name.
"""
import os, sys, json, struct, argparse, subprocess
from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
LIB = dict(togl='libtogl', shaderapidx9='shaderapidx9', dbg='stdshader_dbg', dx9='stdshader_dx9')

ap = argparse.ArgumentParser()
ap.add_argument('-m', required=True); ap.add_argument('json'); ap.add_argument('--why', action='store_true')
a = ap.parse_args()
lib = LIB[a.m]

so = ELFFile(open(f'{BIN}/{lib}.so', 'rb'))
text = so.get_section_by_name('.text')
data, base = text.data(), text['sh_addr']
fde = {}
for e in so.get_dwarf_info().EH_CFI_entries():
    h = getattr(e, 'header', None)
    if h is not None and 'initial_location' in h:
        fde[h['initial_location']] = h['address_range']

m = subprocess.run([os.path.join(HERE, 'maps', 'merged.sh'), lib], capture_output=True, text=True).stdout.strip()
names = {int(l.split('\t')[0], 16): l.split('\t')[1] for l in open(m) if not l.startswith('#')}
rows = json.load(open(a.json))
claimed = {int(r['retail'], 16) for r in rows if r['retail']}
ours = {r['name'] for r in rows}


def thunk(ad):
    b = data[ad - base:ad - base + fde[ad]]
    adj = None
    if b[:4] == b'\x81\x6c\x24\x04':          # sub imm32, 4(%esp)
        adj, k = struct.unpack('<i', b[4:8])[0], 8
    elif b[:4] == b'\x83\x6c\x24\x04':        # sub imm8, 4(%esp)
        adj, k = struct.unpack('<b', b[4:5])[0], 5
    elif b[:4] == b'\x81\x44\x24\x04':        # add imm32, 4(%esp)
        adj, k = -struct.unpack('<i', b[4:8])[0], 8
    elif b[:4] == b'\x83\x44\x24\x04':        # add imm8, 4(%esp)
        adj, k = -struct.unpack('<b', b[4:5])[0], 5
    else:
        return None
    if b[k] == 0xeb:
        return adj, ad + k + 2 + struct.unpack('<b', b[k + 1:k + 2])[0]
    if b[k] != 0xe9:
        return None
    return adj, ad + k + 5 + struct.unpack('<i', b[k + 1:k + 5])[0]


n = 0
for ad in sorted(fde):
    if ad in claimed or names.get(ad, '').startswith('_ZTh') and names[ad] in ours:
        continue
    t = thunk(ad)
    if not t:
        continue
    if t[1] not in names or not names[t[1]].startswith('_Z'):
        if a.why:
            print(f'# {ad:#x} target {t[1]:#x} unnamed', file=sys.stderr)
        continue
    cand = f'_ZThn{t[0]}_{names[t[1]][2:]}'
    if a.why and cand not in ours:
        print(f'# {ad:#x} {cand} not ours', file=sys.stderr)
    if cand in ours and names.get(ad) != cand:
        print(f'{ad:#x} {cand}\t# was {names.get(ad, "unnamed")}')
        n += 1
print(f'# {n} names', file=sys.stderr)
