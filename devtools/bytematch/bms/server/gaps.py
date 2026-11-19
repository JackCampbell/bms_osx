#!/usr/bin/env python3
"""Rank this lane's loose TUs (game/server, game/shared minus the Crowbar lists and archive members) by retail
bytes that are not byte-exact anywhere, from a full-build result overlaid with newer subset results.

usage: gaps.py BASE.json [NEWER.json ...] [--top N]
  Later files override earlier ones object by object (pass subset results oldest first).
  Prints per-TU gap/missing/differ/total bytes, then the largest functions (missing = no function of that
  name in our objects, diff = present but not exact)."""
import glob, json, sys

MANIFEST = 'devtools/bytematch/bms/manifest-server/server.manifest.json'
args = [a for a in sys.argv[1:] if not a.startswith('--')]
top = int(sys.argv[sys.argv.index('--top') + 1]) if '--top' in sys.argv else 40
if '--top' in sys.argv:
    args.remove(sys.argv[sys.argv.index('--top') + 1])

m = json.load(open(MANIFEST))
F = m['function_fields']
crowbar = set()
for p in glob.glob('/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-*.txt'):
    crowbar |= {l.strip() for l in open(p) if l.strip()}

res = {}
for f in args:
    objs = {}
    for r in json.load(open(f)):
        objs.setdefault(r['obj'], []).append(r)
    res.update(objs)
exact = {r['name'] for rs in res.values() for r in rs if r['status'] == 'exact'}
present = {r['name'] for rs in res.values() for r in rs}

rows, fns = [], []
for tu in m['tus']:
    f = tu['file']
    if not f.startswith(('game/server/', 'game/shared/')) or f in crowbar or tu['object'] != 'loose':
        continue
    gap = miss = tot = 0
    for fn in tu.get('functions', []):
        d = dict(zip(F, fn))
        sz = d.get('size') or 0
        tot += sz
        if d['name'] in exact:
            continue
        gap += sz
        st = 'diff' if d['name'] in present else 'missing'
        miss += sz if st == 'missing' else 0
        fns.append((sz, st, f, d['dem'] or d['name']))
    rows.append((gap, miss, gap - miss, tot, f, tu['classification']))
print('gap missing differ total file class')
for r in sorted(rows, reverse=True)[:top]:
    print(*r)
print('\nlargest functions')
for r in sorted(fns, reverse=True)[:top * 3]:
    print(*r)
