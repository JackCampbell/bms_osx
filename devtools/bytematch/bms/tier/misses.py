#!/usr/bin/env python3
"""Per-TU miss report from fnmatch_named.py JSON, plus retail functions we never emit.

usage: misses.py <result.json> [<retail_srv.so>] [--obj regex] [--all]

Without --all, prints only objects that still have misses. With a retail module, also
lists retail functions inside the address span covered by our named functions that
have no same-named function in our objects ("absent"): for a statically linked
library such as tier1 this is the span of its archive members in the retail link.
"""
import sys, json, re, argparse, collections, os
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'linux'))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('json')
    ap.add_argument('retail', nargs='?')
    ap.add_argument('--obj')
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    rows = json.load(open(a.json))
    per = collections.defaultdict(list)
    for r in rows:
        if a.obj and not re.search(a.obj, r['obj']):
            continue
        per[r['obj']].append(r)
    full = 0
    for obj in sorted(per):
        named = [r for r in per[obj] if r['status'] != 'unnamed']
        miss = [r for r in named if r['status'] != 'exact']
        if not miss:
            full += bool(named)
        if not miss and not a.all:
            continue
        nb = sum(r['size'] for r in named)
        eb = sum(r['size'] for r in named if r['status'] == 'exact')
        print(f"== {obj}: {len(named) - len(miss)}/{len(named)} fns, {eb}/{nb} bytes")
        for r in sorted(miss, key=lambda r: -r['size']):
            print(f"   {r['size']:6d} {r['cls'] or '':24s} {r['retail'] or '':10s} {r['name']}")
    print(f"objects fully exact: {full}/{sum(1 for o in per if any(r['status'] != 'unnamed' for r in per[o]))}")
    if not a.retail:
        return
    from fnmatch_named import load_retail
    R = load_retail(a.retail)
    ours = {r['name'] for r in rows}
    addrs = [int(r['retail'], 16) for r in rows if r['retail']]
    lo, hi = min(addrs), max(addrs)
    absent = sorted((v[0], v[1], n) for n, lst in R['names'].items() for v in lst
                    if lo <= v[0] <= hi and n not in ours)
    print(f"absent retail functions in [{lo:#x},{hi:#x}]: {len(absent)}, {sum(s for _, s, _ in absent)} bytes")
    for addr, size, n in absent:
        print(f"   {addr:#10x} {size:6d} {n}")


if __name__ == '__main__':
    main()
