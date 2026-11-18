#!/usr/bin/env python3
"""Summarize fnmatch_named.py JSON results of the UI lane: one line per result file.

usage: summarize.py [--tus] res/*.json

named/exact/fn%/B%: functions whose name the retail map knows, and how many are byte-exact
at that address. found: every compiled function (named or not) whose masked bytes occur
somewhere in retail .text (needs a run without --no-search). fullTU: objects whose named
functions are all exact (objects with at least one named function).
"""
import sys, json, collections


def main():
    args = sys.argv[1:]
    tus = '--tus' in args
    args = [a for a in args if a != '--tus']
    print(f"{'result':30} {'named':>6} {'exact':>6} {'fn%':>6} {'exactB':>8} {'B%':>6} "
          f"{'found':>11} {'fullTU':>7}  {'same_ops':>8} {'near':>5} {'diff':>5}")
    for p in args:
        d = json.load(open(p))
        named = [r for r in d if r['status'] != 'unnamed']
        ex = [r for r in named if r['status'] == 'exact']
        nb = sum(r['size'] for r in named)
        eb = sum(r['size'] for r in ex)
        found = sum(1 for r in d if r['found'])
        c = collections.Counter((r['cls'] or '').replace('sizediff_', '') for r in named if r['status'] != 'exact')
        per = collections.defaultdict(lambda: [0, 0, 0, 0])
        for r in named:
            q = per[r['obj']]
            q[0] += 1; q[2] += r['size']
            if r['status'] == 'exact':
                q[1] += 1; q[3] += r['size']
        full = sum(1 for q in per.values() if q[0] == q[1])
        name = p.rsplit('/', 1)[-1].replace('.json', '')
        print(f"{name:30} {len(named):6} {len(ex):6} {100*len(ex)/max(1,len(named)):6.1f} {eb:8} "
              f"{100*eb/max(1,nb):6.1f} {found:5}/{len(d):<5} {full:3}/{len(per):<3}  "
              f"{c['same_ops']:8} {c['near']:5} {c['different']:5}")
        if tus:
            allc = collections.Counter(r['obj'] for r in d)
            fc = collections.Counter(r['obj'] for r in d if r['found'])
            for o in sorted(allc):
                q = per.get(o, [0, 0, 0, 0])
                print(f"    {o:34} named {q[1]:4}/{q[0]:<4} found {fc[o]:4}/{allc[o]:<4}")


if __name__ == '__main__':
    main()
