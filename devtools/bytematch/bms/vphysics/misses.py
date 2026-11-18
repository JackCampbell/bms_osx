#!/usr/bin/env python3
"""Summarize non-exact named functions of fnmatch_named.py results, per object.

usage: misses.py <res.json> [...] [--obj REGEX] [--cls same_ops|near|...] [-v]
Prints per object: named, exact, miss count by class and missed bytes, sorted by missed
bytes. -v lists each missed function (demangled) with class and size.
"""
import sys, json, re, collections, subprocess

args = [a for a in sys.argv[1:]]
verbose = '-v' in args
objre = clsre = None
if '--obj' in args:
    objre = re.compile(args[args.index('--obj') + 1])
if '--cls' in args:
    clsre = re.compile(args[args.index('--cls') + 1])
files = [a for i, a in enumerate(args) if a.endswith('.json')]
rows = collections.defaultdict(lambda: dict(named=0, exact=0, miss=collections.Counter(), mb=0, fns=[]))
for p in files:
    for f in json.load(open(p)):
        if f['status'] == 'unnamed' or not f['section'].startswith('.text'):
            continue
        if objre and not objre.search(f['obj']):
            continue
        r = rows[f['obj']]
        r['named'] += 1
        if f['status'] == 'exact':
            r['exact'] += 1
            continue
        c = f.get('cls') or f['status']
        if clsre and not clsre.search(c):
            continue
        r['miss'][c] += 1
        r['mb'] += f['size']
        r['fns'].append((f['size'], c, f['name']))
names = sorted({n for r in rows.values() for _, _, n in r['fns']})
dem = dict(zip(names, subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True,
                                     text=True).stdout.split('\n')))
for o, r in sorted(rows.items(), key=lambda kv: -kv[1]['mb']):
    if not r['fns']:
        continue
    print(f"{o:40} {r['exact']:4}/{r['named']:<4} missB {r['mb']:7}  {dict(r['miss'])}")
    if verbose:
        for s, c, n in sorted(r['fns'], reverse=True):
            print(f'    {s:6} {c:20} {dem.get(n, n)}')
