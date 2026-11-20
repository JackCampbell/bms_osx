#!/usr/bin/env python3
"""Name the retail functions next to each object's claimed span by masked bytes, in link order.

usage: pairorder.py -m <togl|shaderapidx9|dbg|dx9> <render.sh/tu.sh result json> <objdir>... [--all]
For every object in the json, the retail functions that no row claims and that lie between the
previous object's last claimed function and the next object's first one are compared with the object's functions that have no retail
address: equal size and equal bytes outside our relocation sites. Identical copies (template
COMDATs such as CUtlVector<CShaderParam*> destructors, which pairbytes.py skips as not unique)
are paired in address order on both sides. Prints `ADDR NAME` lines for maps/<lib>.fix.
Aliases at one address (D1/D2) count once; the D2/C2 name is printed. --all also pairs functions
the json calls named_diff.
"""
import os, sys, json, bisect, argparse, collections
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
LIB = dict(togl='libtogl', shaderapidx9='shaderapidx9', dbg='stdshader_dbg', dx9='stdshader_dx9')

ap = argparse.ArgumentParser()
ap.add_argument('-m', required=True); ap.add_argument('json'); ap.add_argument('objdirs', nargs='+')
ap.add_argument('--all', action='store_true')
a = ap.parse_args()

so = ELFFile(open(f'{BIN}/{LIB[a.m]}.so', 'rb'))
text = so.get_section_by_name('.text')
tdata, tbase = text.data(), text['sh_addr']
fde = {}
for e in so.get_dwarf_info().EH_CFI_entries():
    h = getattr(e, 'header', None)
    if h is not None and 'initial_location' in h:
        fde[h['initial_location']] = h['address_range']
raddrs = sorted(fde)

rows = json.load(open(a.json))
claimed = {}
span = collections.defaultdict(list)
for r in rows:
    if r['retail']:
        ad = int(r['retail'], 16)
        claimed[ad] = r['obj']
        if not r['name'].startswith(('_GLOBAL__sub_I', '_Z41__static_init')):
            span[r['obj']].append(ad)
order = sorted(span, key=lambda o: min(span[o]))


def objpath(o):
    for d in a.objdirs:
        p = os.path.join(d, o)
        if os.path.exists(p):
            return p


def our_funcs(path):
    elf = ELFFile(open(path, 'rb'))
    rel = collections.defaultdict(list)
    for s in elf.iter_sections():
        if isinstance(s, RelocationSection):
            rel[s['sh_info']] += [x['r_offset'] for x in s.iter_relocations()]
    at = collections.OrderedDict()
    for sym in elf.get_section_by_name('.symtab').iter_symbols():
        if sym['st_info']['type'] != 'STT_FUNC' or not sym['st_size']:
            continue
        key = (sym['st_shndx'], sym['st_value'])
        at.setdefault(key, []).append(sym)
    out = []
    for (sec, lo), syms in sorted(at.items()):
        names = [s.name for s in syms]
        pick = next((n for n in names if n.endswith(('D2Ev', 'C2Ev')) or 'D2E' in n or 'C2E' in n), names[0])
        sz = syms[0]['st_size']
        code = elf.get_section(sec).data()[lo:lo + sz]
        sites = [x - lo for x in rel[sec] if lo <= x < lo + sz]
        keep = [i for i in range(sz) if not any(s <= i < s + 4 for s in sites)]
        out.append((names, pick, sz, keep, bytes(code[i] for i in keep)))
    return out


want = {'unnamed'} | ({'named_diff'} if a.all else set())
free = collections.defaultdict(set)
for r in rows:
    if r['status'] in want:
        free[r['obj']].add(r['name'])

used = set()
out = []
for i, o in enumerate(order):
    path = objpath(o)
    if not path or not free[o]:
        continue
    lo_c, hi_c = min(span[o]), max(span[o])
    prev_hi = max(span[order[i - 1]]) if i else 0
    next_lo = min(span[order[i + 1]]) if i + 1 < len(order) else 1 << 32
    gap = [x for x in raddrs if prev_hi < x < next_lo and x not in claimed]
    cands = [f for f in our_funcs(path) if any(n in free[o] for n in f[0])]
    for names, pick, sz, keep, key in cands:
        for x in gap:
            if x in used or fde[x] != sz:
                continue
            code = tdata[x - tbase:x - tbase + sz]
            if bytes(code[k] for k in keep) == key:
                used.add(x)
                out.append((x, pick, o))
                break
for x, n, o in sorted(out):
    print(f'{x:#x} {n}\t# {o}')
print(f'# {len(out)} names', file=sys.stderr)
