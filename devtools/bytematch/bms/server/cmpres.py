#!/usr/bin/env python3
"""Compare two fnmatch_named.py --json results (old, new): per-object exact counts, gains, losses.

usage: cmpres.py OLD.json NEW.json [--objs a.o,b.o] [--list]
With --objs (or by default, the objects present in NEW) only those objects are compared.
"""
import argparse
import collections
import json


def load(p):
    return json.load(open(p))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('old')
    ap.add_argument('new')
    ap.add_argument('--objs')
    ap.add_argument('--all-objs', action='store_true', help='compare every object of OLD too')
    ap.add_argument('--list', action='store_true')
    a = ap.parse_args()
    old, new = load(a.old), load(a.new)
    objs = set(a.objs.split(',')) if a.objs else {r['obj'] for r in new}
    if a.all_objs:
        objs |= {r['obj'] for r in old}

    def index(rows):
        d = {}
        for r in rows:
            if r['obj'] in objs and r['status'] != 'unnamed':
                d.setdefault((r['obj'], r['name']), r)
        return d
    o, n = index(old), index(new)
    per = collections.defaultdict(lambda: [0, 0, 0, 0])
    gained, lost = [], []
    for k in set(o) | set(n):
        ro, rn = o.get(k), n.get(k)
        eo = ro is not None and ro['status'] == 'exact'
        en = rn is not None and rn['status'] == 'exact'
        p = per[k[0]]
        p[0] += eo
        p[1] += en
        p[2] += 1 if ro else 0
        p[3] += 1 if rn else 0
        if en and not eo:
            gained.append(k)
        if eo and not en:
            lost.append(k)
    tot = [sum(p[i] for p in per.values()) for i in range(4)]
    eb = lambda d: sum(r['size'] for r in d.values() if r['status'] == 'exact')
    print(f'exact {tot[0]} -> {tot[1]} ({tot[1] - tot[0]:+d}); named {tot[2]} -> {tot[3]}; '
          f'exact bytes {eb(o)} -> {eb(n)}; gained {len(gained)} lost {len(lost)}')
    for ob, p in sorted(per.items(), key=lambda kv: kv[1][1] - kv[1][0]):
        if p[0] != p[1] or a.list:
            print(f'  {ob:40} {p[0]:5} -> {p[1]:5} ({p[1] - p[0]:+d})  named {p[2]}/{p[3]}')
    if a.list:
        for k in sorted(lost):
            print('  LOST  ', *k)
        for k in sorted(gained):
            print('  GAINED', *k)


if __name__ == '__main__':
    main()
