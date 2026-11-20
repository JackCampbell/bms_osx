#!/usr/bin/env python3
"""Near misses of the lane's TUs by retail size (largest first): 'SIZE OURS TU MANGLED DEMANGLED'.

usage: misslist.py [JSONDIR]    (default obj_logs/npc2)
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
d = json.load(open(os.path.join(HERE, '..', 'manifest-server', 'server.manifest.json')))
ff = d['function_fields']
jd = sys.argv[1] if len(sys.argv) > 1 else os.path.join(TREE, 'obj_logs', 'npc2')
rows = []
for l in open(os.path.join(HERE, 'files.txt')):
    tu = os.path.basename(l.strip())
    if not tu:
        continue
    js = os.path.join(jd, tu[:-4] + '.json')
    if not os.path.exists(js):
        continue
    ours = {r['name']: r for r in json.load(open(js))}
    t = next(t for t in d['tus'] if t['basename'] == tu or t['file'].endswith('/' + tu))
    for f in t['functions']:
        f = dict(zip(ff, f))
        r = ours.get(f['name'])
        if f['kind'] == 'startup' or not r or r['status'] == 'exact':
            continue
        rows.append((f['size'], r['size'], tu[:-4], f['name'], f['dem']))
for row in sorted(rows, reverse=True):
    print('%6d %6d %-22s %s %s' % row)
