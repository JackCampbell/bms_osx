#!/usr/bin/env python3
"""Per-object summary of an fnmatch_named.py --json result.

usage: tu_summary.py <result.json> [baseline.json]
With a baseline, prints per-object deltas and lists functions that regressed (exact -> miss).
"""
import sys, json, collections


def load(p):
    per = collections.defaultdict(lambda: dict(n=0, e=0, nb=0, eb=0, cls=collections.Counter()))
    status = {}
    for r in json.load(open(p)):
        if r['status'] == 'unnamed':
            continue
        o = per[r['obj']]
        o['n'] += 1
        o['nb'] += r['size']
        status[(r['obj'], r['name'])] = r['status']
        if r['status'] == 'exact':
            o['e'] += 1
            o['eb'] += r['size']
        else:
            o['cls'][(r['cls'] or '?').replace('sizediff_', 'sz_')] += 1
    return per, status


def main():
    cur, cs = load(sys.argv[1])
    base, bs = load(sys.argv[2]) if len(sys.argv) > 2 else ({}, {})
    tot = dict(n=0, e=0, nb=0, eb=0)
    full = 0
    print(f"{'object':34} {'named':>6} {'exact':>6} {'fn%':>6} {'bytes%':>7} {'d_exact':>7}  misses")
    for k in sorted(cur, key=lambda k: -(cur[k]['nb'] - cur[k]['eb'])):
        o = cur[k]
        for f in tot:
            tot[f] += o[f]
        full += o['n'] == o['e']
        d = o['e'] - base[k]['e'] if k in base else ''
        cls = ' '.join(f"{c}:{n}" for c, n in o['cls'].most_common())
        print(f"{k:34} {o['n']:6} {o['e']:6} {100*o['e']/o['n']:6.1f} {100*o['eb']/max(o['nb'],1):7.1f} {d!s:>7}  {cls}")
    print(f"{'TOTAL':34} {tot['n']:6} {tot['e']:6} {100*tot['e']/tot['n']:6.1f} {100*tot['eb']/tot['nb']:7.1f}"
          f"  full TUs {full}/{len(cur)}")
    reg = [k for k, s in bs.items() if s == 'exact' and cs.get(k) not in (None, 'exact')]
    if reg:
        print(f"\nREGRESSED ({len(reg)}):")
        for o, n in sorted(reg):
            print(f"  {o} {n}")


if __name__ == '__main__':
    main()
