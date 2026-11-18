#!/usr/bin/env python3
"""Summarize fnmatch_named.py JSON results: one line per file.

usage: summarize.py res/*.json
"""
import sys, json, collections


def main():
    print(f"{'result':34} {'named':>6} {'exact':>6} {'fn%':>6} {'bytes':>9} {'exactB':>9} {'B%':>6}  "
          f"{'same_ops':>8} {'near':>5} {'diff':>5}")
    for p in sys.argv[1:]:
        d = json.load(open(p))
        named = [r for r in d if r['status'] != 'unnamed']
        ex = [r for r in named if r['status'] == 'exact']
        nb = sum(r['size'] for r in named)
        eb = sum(r['size'] for r in ex)
        c = collections.Counter()
        for r in named:
            if r['status'] != 'exact':
                k = (r['cls'] or '').replace('sizediff_', '')
                c[k] += 1
        name = p.rsplit('/', 1)[-1].replace('.json', '')
        print(f"{name:34} {len(named):6} {len(ex):6} {100*len(ex)/max(1,len(named)):6.1f} {nb:9} {eb:9} "
              f"{100*eb/max(1,nb):6.1f}  {c['same_ops']:8} {c['near']:5} {c['different']:5}")


if __name__ == '__main__':
    main()
