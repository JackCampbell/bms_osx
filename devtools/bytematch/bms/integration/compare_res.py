#!/usr/bin/env python3
"""Per-function regressions between two report.py result dirs ($OUT/<variant>/res).

usage: compare_res.py <old res dir> <new res dir> [module ...]
Prints, per module, functions exact in old but not exact in new (grouped by object), and the
exact counts on both sides by function name.
"""
import collections, json, os, sys


def load(path):
    rows = json.load(open(path))
    by = {}
    for r in rows:
        by.setdefault(r['name'], r)
    return by


def main():
    old, new = sys.argv[1], sys.argv[2]
    mods = sys.argv[3:] or sorted(f[:-5] for f in os.listdir(new)
                                  if f.endswith('.json') and os.path.exists(os.path.join(old, f)))
    for m in mods:
        po, pn = os.path.join(old, m + '.json'), os.path.join(new, m + '.json')
        if not (os.path.exists(po) and os.path.exists(pn)):
            continue
        o, n = load(po), load(pn)
        eo = {k for k, r in o.items() if r['status'] == 'exact'}
        en = {k for k, r in n.items() if r['status'] == 'exact'}
        lost = sorted(eo - en)
        print('== %s: exact %d -> %d (by name), lost %d, gained %d' % (m, len(eo), len(en), len(lost), len(en - eo)))
        if not lost:
            continue
        g = collections.defaultdict(list)
        for k in lost:
            r = n.get(k)
            g[o[k]['obj']].append('%s [%s]' % (k, r['status'] if r else 'absent'))
        for obj, fs in sorted(g.items(), key=lambda kv: -len(kv[1])):
            print('  %s: %d' % (obj, len(fs)))
            for f in fs[:6]:
                print('    ' + f[:150])


if __name__ == '__main__':
    main()
