#!/usr/bin/env python3
"""Emit extra.map rows for unnamed C1/C2 and D1/D2 that share size with a named twin.

The named twin already has a retail address. GCC emits both names at one FDE.
"""
import collections, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
MAPS = os.path.normpath(os.path.join(HERE, '..', 'maps'))
INT14 = '/Volumes/Expansion/mac-ports/blackmesa-work/int14/int14-final-res'
REMATCH = '/Volumes/Storage/sco/bms-survey/bms-r10-unnamed-scratch'
# Itanium complete/base ctor-dtor: C1/C2 and D1/D2, including argument suffixes (C1Eb, C1EPKc).
PAIRS = (('C1E', 'C2E'), ('C2E', 'C1E'), ('D1E', 'D2E'), ('D2E', 'D1E'))


def load_existing(path):
    have = set()
    if not os.path.exists(path):
        return have
    for line in open(path):
        if line.startswith('#') or not line.strip() or '\t' not in line:
            continue
        f = line.split('\t')
        if len(f) >= 2:
            have.add(f[1])
    return have


def aliases(rows):
    byobj = collections.defaultdict(list)
    for r in rows:
        byobj[r['obj']].append(r)
    out = []
    for o, lst in byobj.items():
        named = [r for r in lst if r['status'] != 'unnamed' and r.get('retail')]
        for r in lst:
            if r['status'] != 'unnamed':
                continue
            nm = r['name']
            for a, b in PAIRS:
                i = nm.rfind(a)
                if i < 0:
                    continue
                alt = nm[:i] + b + nm[i + len(a):]
                twins = [t for t in named if t['name'] == alt and t['size'] == r['size']]
                if twins:
                    t = twins[0]
                    out.append((int(t['retail'], 16), r['name'], r['size'], t['name'], o, t['status']))
                    break
    out.sort()
    return out


def emit(mod, rows, header_note):
    path = os.path.join(MAPS, mod + '.lnx.extra.map')
    have = load_existing(path)
    new = [r for r in rows if r[1] not in have]
    if not new:
        print(f'{mod}: 0 new alias rows ({len(rows)} found, all already mapped)', file=sys.stderr)
        return 0
    exists = os.path.exists(path)
    with open(path, 'a') as f:
        if not exists:
            f.write('# Black Mesa build 26713286, Linux %s.so: supplemental rows from bms-r10-unnamed2.\n' % mod)
            f.write('# ADDR\tNAME\tSIZE\tCONFIDENCE\tMETHOD\tEVIDENCE\n')
        else:
            f.write('\n# bms-r10-unnamed2: %s\n' % header_note)
        for addr, name, size, twin, obj, st in new:
            f.write('%s\t%s\t%d\t0.99\tctor-dtor-alias\tsame-address alias of %s %s %s\n' % (
                hex(addr), name, size, twin, obj, st))
    print(f'{mod}: wrote {len(new)} alias rows to {path} ({len(rows) - len(new)} already present)', file=sys.stderr)
    return len(new)


def main():
    jobs = [
        ('client', os.path.join(REMATCH, 'client-full.json'),
         'unnamed C1/C2 D1/D2 aliases of named twins after r10-unnamed rematch'),
        ('engine', os.path.join(REMATCH, 'engine-full.json'),
         'unnamed C1/C2 D1/D2 aliases of named twins after r10-unnamed rematch'),
        ('server', os.path.join(INT14, 'server.json'),
         'unnamed C1/C2 D1/D2 aliases of named twins (stripped server map lacked GCC complete/base aliases)'),
        ('dedicated', os.path.join(INT14, 'dedicated.json'),
         'unnamed C1/C2 D1/D2 aliases of named twins'),
        ('GameUI', os.path.join(INT14, 'GameUI.json'),
         'unnamed C1/C2 D1/D2 aliases of named twins'),
        ('GameUI2', os.path.join(INT14, 'GameUI2.json'),
         'unnamed C1/C2 D1/D2 aliases of named twins'),
        ('BlackMesaUI', os.path.join(INT14, 'BlackMesaUI.json'),
         'unnamed C1/C2 D1/D2 aliases of named twins'),
    ]
    n = 0
    for mod, path, note in jobs:
        rows = json.load(open(path))
        n += emit(mod, aliases(rows), note)
    print(f'total new rows {n}', file=sys.stderr)


if __name__ == '__main__':
    main()
