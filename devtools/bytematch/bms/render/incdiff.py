#!/usr/bin/env python3
"""Per stdshader_dx9 TU: combo tables the retail static initializer registers vs the fxctmp9
headers our .cpp includes (in order). Prints only TUs that differ.

usage: incdiff.py <initscan.json> [tu ...]     (initscan.py -m dx9 --json out.json)
"""
import json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SD = os.path.normpath(os.path.join(HERE, '../../../../materialsystem/stdshaders'))
scan = json.load(open(sys.argv[1]))
only = set(sys.argv[2:])
for e in scan:
    m = re.match(r'_GLOBAL__sub_I_(.+)\.cpp$', e.get('name') or '')
    if not m:
        continue
    tu = m.group(1)
    if only and tu not in only:
        continue
    retail = [ev[1] for ev in e['events'] if ev[0] == 'combo']
    path = os.path.join(SD, tu + '.cpp')
    if not os.path.exists(path):
        continue
    ours = [x[:-4] for x in re.findall(r'^\s*#\s*include\s+"([^"]+\.inc)"', open(path, encoding='latin-1').read(), re.M)]
    rl = [r.lower() for r in retail]
    ol = [o.lower() for o in ours]
    if rl == ol:
        continue
    missing = [r for r in retail if r.lower() not in ol]
    extra = [o for o in ours if o.lower() not in rl]
    order = 'same set, different order' if not missing and not extra else ''
    print(f'{tu}: missing {missing} extra {extra} {order}'.rstrip())
