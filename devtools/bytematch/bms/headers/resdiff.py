#!/usr/bin/env python3
"""Compare two fnmatch_named.py --json results (before, after) of one module.

usage: resdiff.py BEFORE.json AFTER.json [-v]

Prints exact counts, gains and losses (named functions keyed by object and name, one
entry per retail address), and with -v the names of every gain and loss.
"""
import json
import sys


def load(path):
    out = {}
    for r in json.load(open(path)):
        if r.get('status') == 'unnamed':
            continue
        out[(r['obj'], r['name'], r.get('retail'))] = r
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('-')]
    verbose = '-v' in sys.argv
    before, after = load(args[0]), load(args[1])
    ex_b = {k for k, r in before.items() if r['status'] == 'exact'}
    ex_a = {k for k, r in after.items() if r['status'] == 'exact'}
    gains, losses = sorted(ex_a - ex_b), sorted(ex_b - ex_a)
    print(f'exact {len(ex_b)} / {len(before)} -> {len(ex_a)} / {len(after)}: '
          f'+{len(gains)} -{len(losses)} (net {len(ex_a) - len(ex_b):+d})')
    if verbose:
        for tag, keys in (('+', gains), ('-', losses)):
            for k in keys:
                print(f'{tag} {k[0]} {k[1]}')


if __name__ == '__main__':
    main()
