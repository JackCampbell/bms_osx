#!/usr/bin/env python3
"""Position-pair remaining unnamed functions between named anchors (pairpos.py for any module).

usage: pair_pos.py client [server engine ...]
Prints extra.map rows. Size ratio default 0.35.
"""
import collections, json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
LINUX = os.path.normpath(os.path.join(HERE, '..', 'linux'))
sys.path.insert(0, HERE)
sys.path.insert(0, LINUX)
from elftools.elf.elffile import ELFFile
import pair_unnamed as P
import fnmatch_named as F

RATIO = 0.35
RES = P.RES
OBJS = P.OBJS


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
    return min(x, y) / max(x, y) if x and y else 0.0


def align(ours, rets, fde):
    n, m = len(ours), len(rets)
    if n == m:
        return list(zip(ours, rets))
    best = [[0.0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best[i][j] = max(best[i + 1][j], best[i][j + 1],
                             best[i + 1][j + 1] + sim(ours[i][1], fde[rets[j]]))
    i = j = 0
    out = []
    while i < n and j < m:
        if best[i][j] == best[i + 1][j + 1] + sim(ours[i][1], fde[rets[j]]):
            out.append((ours[i], rets[j]))
            i += 1
            j += 1
        elif best[i][j] == best[i + 1][j]:
            i += 1
        else:
            j += 1
    return out


def pair_mod(mod):
    spec = P.MODS[mod]
    rows = json.load(open(os.path.join(RES, mod + '.json')))
    byobj = collections.defaultdict(dict)
    claimed = set()
    unnamed = set()
    for r in rows:
        byobj[r['obj']][r['name']] = r
        if r['retail'] and r['status'] != 'unnamed':
            claimed.add(int(r['retail'], 16))
        if r['status'] == 'unnamed':
            unnamed.add((r['obj'], r['name']))
    fde = P.fdes(spec['retail'])
    raddrs = sorted(fde)
    objdir = os.path.join(OBJS, spec['obj'])
    n = 0
    print(f'# position pairs for {mod}')
    for o in sorted(byobj):
        path = os.path.join(objdir, o)
        if not os.path.exists(path):
            continue
        seq = []
        for names, sz in our_funcs(path):
            r = next((byobj[o][n] for n in names if n in byobj[o]), None)
            if r is None:
                continue
            ad = int(r['retail'], 16) if r['retail'] and r['status'] != 'unnamed' else None
            seq.append((names, sz, ad, r['status']))
        anchors = [k for k, s in enumerate(seq) if s[2] is not None]
        if not anchors:
            continue
        bounds = [(-1, None)] + [(k, seq[k][2]) for k in anchors] + [(len(seq), None)]
        for (k0, a0), (k1, a1) in zip(bounds, bounds[1:]):
            ours = [(s[0], s[1]) for s in seq[k0 + 1:k1] if s[3] == 'unnamed']
            if not ours or a0 is None or a1 is None or a1 < a0:
                continue
            rets = [x for x in raddrs if a0 < x < a1 and x not in claimed]
            for (names, sz), x in align(ours, rets, fde):
                name = next((n for n in names if 'D2E' in n or 'C2E' in n), names[0])
                if (o, name) not in unnamed and not any((o, n) in unnamed for n in names):
                    continue
                name = next((n for n in names if (o, n) in unnamed), name)
                ratio = 1 - sim(sz, fde[x])
                tag = '' if ratio <= RATIO else '#? '
                print(f'{tag}{x:#010x}\t{name}\t{sz}\t0.90\tpos\tours {sz} retail {fde[x]} {o}')
                n += not tag
                claimed.add(x)
    print(f'# {n} pairs within ratio {RATIO}', file=sys.stderr)


def main():
    for mod in (sys.argv[1:] or ['client']):
        pair_mod(mod)


if __name__ == '__main__':
    main()
