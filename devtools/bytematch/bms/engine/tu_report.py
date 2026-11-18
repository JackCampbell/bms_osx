#!/usr/bin/env python3
"""Per-object view of fnmatch_named.py results, cheapest wins first.

usage: tu_report.py res.json [--base old.json] [--obj REGEX] [--misses] [--top N]

Columns: named, exact, missing functions by class, missed bytes. With --base, adds the
per-object delta in exact functions and lists functions that regressed (exact in base,
not exact now). --misses prints every non-exact function of the selected objects.
"""
import sys, json, re, argparse, collections


def load(p):
    rows = json.load(open(p))
    return [r for r in rows if r['status'] != 'unnamed']


def per_obj(rows):
    d = collections.defaultdict(list)
    for r in rows:
        d[r['obj']].append(r)
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('res')
    ap.add_argument('--base')
    ap.add_argument('--obj')
    ap.add_argument('--misses', action='store_true')
    ap.add_argument('--top', type=int, default=0)
    a = ap.parse_args()
    rows = load(a.res)
    objs = per_obj(rows)
    base = None
    if a.base:
        b = load(a.base)
        base = {(r['obj'], r['name']): r['status'] == 'exact' for r in b}
        bobj = per_obj(b)
    pat = re.compile(a.obj) if a.obj else None
    tab = []
    for o, rs in objs.items():
        if pat and not pat.search(o):
            continue
        ex = [r for r in rs if r['status'] == 'exact']
        miss = [r for r in rs if r['status'] != 'exact']
        c = collections.Counter((r['cls'] or '').replace('sizediff_', '') for r in miss)
        mb = sum(r['size'] for r in miss)
        delta = ''
        if base is not None:
            prev = sum(1 for r in bobj.get(o, []) if r['status'] == 'exact')
            delta = f"{len(ex) - prev:+d}"
        tab.append((len(miss), mb, o, len(rs), len(ex), c, delta, miss))
    tab.sort(key=lambda t: (t[0] == 0, t[0], t[1]))
    full = sum(1 for t in tab if t[0] == 0)
    nn = sum(t[3] for t in tab); ne = sum(t[4] for t in tab)
    bn = sum(r['size'] for o in objs for r in objs[o] if not pat or pat.search(o))
    be = sum(r['size'] for o in objs for r in objs[o] if (not pat or pat.search(o)) and r['status'] == 'exact')
    print(f"named={nn} exact={ne} ({100*ne/max(1,nn):.1f}%) bytes {be}/{bn} ({100*be/max(1,bn):.1f}%) "
          f"full TUs {full}/{len(tab)}")
    shown = [t for t in tab if t[0]]
    if a.top:
        shown = shown[:a.top]
    for nm, mb, o, n, e, c, delta, miss in shown:
        print(f"{o:40} {e:4}/{n:<4} miss={nm:<4} so={c['same_ops']:<3} near={c['near']:<3} "
              f"diff={c['different']:<3} missB={mb:<6} {delta}")
        if a.misses:
            for r in sorted(miss, key=lambda r: r['size']):
                print(f"    {r['size']:6} {r['cls'] or r['status']:22} {r['name']}")
    if base is not None:
        reg = [r for r in rows if r['status'] != 'exact' and base.get((r['obj'], r['name']))]
        if reg:
            print(f"REGRESSIONS ({len(reg)}):")
            for r in reg:
                print(f"    {r['obj']} {r['name']}")


if __name__ == '__main__':
    main()
