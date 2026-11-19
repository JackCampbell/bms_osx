#!/usr/bin/env python3
"""Pair unnamed functions by position between named anchors (near misses that byte pairing can't name).

usage: pairpos.py -m <togl|shaderapidx9|dbg|dx9> <result json> <objdir>... [-o OBJ] [--ratio R] [--all]
For each object, our functions in link order (section header order, then offset) that have a
retail address are anchors. Between two consecutive anchors, our functions without a retail
address are aligned with the retail functions (FDE starts) between the anchors' retail addresses
that no row claims. Gaps with equal counts pair in order; otherwise an order-preserving alignment
maximises the summed size similarity. Pairs whose sizes differ by more than --ratio (default 0.35)
are printed commented out. Prints `ADDR NAME\t# ours/retail size, obj` lines for maps/<lib>.fix.
--all treats named_diff rows as unnamed too (re-checks the survey's guesses).
"""
import os, sys, json, argparse, collections
from elftools.elf.elffile import ELFFile

BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
LIB = dict(togl='libtogl', shaderapidx9='shaderapidx9', dbg='stdshader_dbg', dx9='stdshader_dx9')

ap = argparse.ArgumentParser()
ap.add_argument('-m', required=True); ap.add_argument('json'); ap.add_argument('objdirs', nargs='+')
ap.add_argument('-o', action='append', help='only these objects')
ap.add_argument('--ratio', type=float, default=0.35)
ap.add_argument('--all', action='store_true')
a = ap.parse_args()

so = ELFFile(open(f'{BIN}/{LIB[a.m]}.so', 'rb'))
fde = {}
for e in so.get_dwarf_info().EH_CFI_entries():
    h = getattr(e, 'header', None)
    if h is not None and 'initial_location' in h:
        fde[h['initial_location']] = h['address_range']
raddrs = sorted(fde)

rows = json.load(open(a.json))
claimed = set()
byobj = collections.defaultdict(dict)
for r in rows:
    byobj[r['obj']][r['name']] = r
    if r['retail'] and not (a.all and r['status'] == 'named_diff'):
        claimed.add(int(r['retail'], 16))


def objpath(o):
    for d in a.objdirs:
        p = os.path.join(d, o)
        if os.path.exists(p):
            return p


def our_funcs(path):
    elf = ELFFile(open(path, 'rb'))
    at = collections.OrderedDict()
    for sym in elf.get_section_by_name('.symtab').iter_symbols():
        if sym['st_info']['type'] != 'STT_FUNC' or not sym['st_size']:
            continue
        sec = elf.get_section(sym['st_shndx'])
        if sec.name.startswith('.text.startup'):
            continue
        at.setdefault((sym['st_shndx'], sym['st_value']), []).append(sym)
    return [([s.name for s in syms], syms[0]['st_size']) for _, syms in sorted(at.items())]


def sim(x, y):
    return min(x, y) / max(x, y)


def align(ours, rets):
    n, m = len(ours), len(rets)
    if n == m:
        return list(zip(ours, rets))
    best = [[0.0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best[i][j] = max(best[i + 1][j], best[i][j + 1],
                             best[i + 1][j + 1] + sim(ours[i][1], fde[rets[j]]))
    i = j = 0; out = []
    while i < n and j < m:
        if best[i][j] == best[i + 1][j + 1] + sim(ours[i][1], fde[rets[j]]):
            out.append((ours[i], rets[j])); i += 1; j += 1
        elif best[i][j] == best[i + 1][j]:
            i += 1
        else:
            j += 1
    return out


want = {'unnamed'} | ({'named_diff'} if a.all else set())
total = 0
for o in sorted(byobj, key=lambda o: min([int(r['retail'], 16) for r in byobj[o].values() if r['retail']] or [1 << 32])):
    if a.o and o not in a.o:
        continue
    path = objpath(o)
    if not path:
        continue
    seq = []
    for names, sz in our_funcs(path):
        r = next((byobj[o][n] for n in names if n in byobj[o]), None)
        if r is None:
            continue
        ad = int(r['retail'], 16) if r['retail'] and r['status'] not in want else None
        seq.append((names, sz, ad, r['status']))
    anchors = [k for k, s in enumerate(seq) if s[2] is not None]
    if not anchors:
        continue
    bounds = [(-1, None)] + [(k, seq[k][2]) for k in anchors] + [(len(seq), None)]
    for (k0, a0), (k1, a1) in zip(bounds, bounds[1:]):
        ours = [(s[0], s[1]) for s in seq[k0 + 1:k1] if s[3] in want]
        if not ours or a0 is None or a1 is None or a1 < a0:
            continue
        rets = [x for x in raddrs if a0 < x < a1 and x not in claimed]
        for (names, sz), x in align(ours, rets):
            name = next((n for n in names if 'D2E' in n or 'C2E' in n), names[0])
            c = '' if 1 - sim(sz, fde[x]) <= a.ratio else '#? '
            print(f'{c}{x:#x} {name}\t# ours {sz} retail {fde[x]}, {o}')
            total += not c
print(f'# {total} pairs within ratio', file=sys.stderr)
