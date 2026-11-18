#!/usr/bin/env python3
"""Compare two fnmatch_named.py result files function by function.

usage: cmp.py <old.json> <new.json> [-v]
Prints gains (now exact), losses (no longer exact), newly named/unnamed functions,
and per-object fully matching TUs. -v lists every changed function.
"""
import sys, json, collections


def load(p):
    r = {}
    for f in json.load(open(p)):
        if f['section'] != '.text' and not f['section'].startswith('.text.'):
            continue
        r[(f['obj'], f['name'])] = f
    return r


def full_tus(r):
    by = collections.defaultdict(list)
    for (o, _), f in r.items():
        if f['status'] != 'unnamed':
            by[o].append(f['status'] == 'exact')
    return {o for o, v in by.items() if v and all(v)}


a, b = load(sys.argv[1]), load(sys.argv[2])
verbose = '-v' in sys.argv
gain = [k for k in b if b[k]['status'] == 'exact' and a.get(k, {}).get('status') != 'exact']
loss = [k for k in a if a[k]['status'] == 'exact' and b.get(k, {}).get('status') != 'exact']
print(f'gains {len(gain)}  losses {len(loss)}')
for k in sorted(loss):
    print('  LOSS', k[0], k[1], b.get(k, {}).get('status'), b.get(k, {}).get('cls'))
if verbose:
    for k in sorted(gain):
        print('  gain', k[0], k[1])
ta, tb = full_tus(a), full_tus(b)
print(f'full TUs {len(ta)} -> {len(tb)}; new: {sorted(tb - ta)}; lost: {sorted(ta - tb)}')
