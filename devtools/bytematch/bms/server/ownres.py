#!/usr/bin/env python3
"""Compare two fnmatch_named JSON results by unique function name, split into this lane's TUs
and Crowbar TUs (crowbar-server-*.txt), so COMDAT re-attribution between objects does not count.
usage: ownres.py OLD.json NEW.json [--list]"""
import json, sys, glob, os
lists = glob.glob('/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-*.txt')
crowbar = set()
for p in lists:
    for l in open(p):
        l = l.strip()
        if l: crowbar.add(os.path.splitext(os.path.basename(l))[0] + '.o')
def load(p):
    own, cb = {}, {}
    for r in json.load(open(p)):
        if r['status'] in ('unnamed',): continue
        d = cb if r['obj'] in crowbar else own
        d[r['name']] = d.get(r['name'], False) or r['status'] == 'exact'
    return own, cb
a, b = load(sys.argv[1]), load(sys.argv[2])
allex = lambda x: {n for d in x for n, e in d.items() if e}
ea, eb = allex(a), allex(b)
for lbl, i in (('own', 0), ('crowbar', 1)):
    na, nb = a[i], b[i]
    xa = sum(na.values()); xb = sum(nb.values())
    print(f'{lbl:8s} exact {xa} / {len(na)} -> {xb} / {len(nb)}')
print(f'any-TU unique exact names {len(ea)} -> {len(eb)}; lost everywhere {len(ea - eb)}')
if '--list' in sys.argv:
    for n in sorted(ea - eb): print('  LOST', n)
    for n in sorted(eb - ea): print('  GAINED', n)
