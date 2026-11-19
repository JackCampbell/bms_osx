#!/usr/bin/env python3
"""Per-object comparison of two fnmatch_named.py results for the same module (e.g. our ivp sources
against a candidate tree): exact functions and exact bytes per object, and which side wins.

usage: objcmp.py <ours.json> <candidate.json> [--only-diff]
Objects are keyed by basename. Retail exact sets are compared by address, so a candidate object
that emits fewer functions only gets credit for what it matches.
"""
import collections
import json
import os
import sys


def per_obj(path):
    d = collections.defaultdict(lambda: {'n': 0, 'e': 0, 'eb': 0, 'b': 0, 'ex': set()})
    for r in json.load(open(path)):
        if r['status'] == 'unnamed' or not r.get('retail'):
            continue
        o = d[os.path.basename(r['obj'])]
        o['n'] += 1
        o['b'] += r['size']
        if r['status'] == 'exact':
            o['e'] += 1
            o['eb'] += r['size']
            o['ex'].add(r['retail'])
    return d


def main():
    a, b = per_obj(sys.argv[1]), per_obj(sys.argv[2])
    only = '--only-diff' in sys.argv
    tot = collections.Counter()
    print(f"{'object':40} {'ours':>11} {'cand':>11} {'oursB':>8} {'candB':>8}  verdict")
    for k in sorted(set(a) | set(b)):
        x, y = a.get(k), b.get(k)
        if y is None:
            verdict = 'cand-missing'
        elif x is None:
            verdict = 'ours-missing'
        else:
            lost = len(x['ex'] - y['ex'])
            gain = len(y['ex'] - x['ex'])
            verdict = ('CAND' if y['eb'] > x['eb'] else 'ours' if y['eb'] < x['eb'] else 'same') + f" +{gain}/-{lost}"
            tot[verdict.split()[0]] += 1
        if only and verdict.startswith('same +0/-0'):
            continue
        xs = f"{x['e']}/{x['n']}" if x else '-'
        ys = f"{y['e']}/{y['n']}" if y else '-'
        print(f"{k:40} {xs:>11} {ys:>11} {x['eb'] if x else 0:8} {y['eb'] if y else 0:8}  {verdict}")
    print(dict(tot))


if __name__ == '__main__':
    main()
