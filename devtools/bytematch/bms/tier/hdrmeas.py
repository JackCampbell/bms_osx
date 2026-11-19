#!/usr/bin/env python3
"""Per-module effect of recompiled objects (hdrtry.sh) against a build tree's baseline objects.

usage: hdrmeas.py <tree> <variant> <tag dir> <objlist> [module ...]

For every _srv module linked in <tree> (variant <variant>, link maps obj_<variant>_srv*/<m>.map),
the changed objects it links (its own object dir plus the archive members its map lists) are
matched against the retail module twice: the tree's copies (baseline) and <tag dir>'s copies.
Unchanged objects give identical results, so the difference is the change's effect. Prints exact
functions and exact bytes per module and the functions that became exact or stopped being exact.
"""
import json, os, re, subprocess, sys, tempfile
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(os.path.join(HERE, '../../../..'))
PY = os.path.join(SRC, 'devtools/bytematch/.venv-bms/bin/python')
FN = os.path.join(SRC, 'devtools/bytematch/bms/linux/fnmatch_named.py')
DEPOT = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286'

tree, var, tagdir, lst = sys.argv[1:5]
only = set(sys.argv[5:])
changed = [l.strip()[2:] if l.startswith('./') else l.strip() for l in open(lst) if l.strip()]
changed = [o for o in changed if os.path.exists(os.path.join(tagdir, o))]
by_dir = defaultdict(set)
for o in changed:
    by_dir[os.path.dirname(o)].add(os.path.basename(o))
# archive name -> object dir (e.g. tier1_srv.a -> tier1/obj_<var>_srv)
arch = {}
for d in by_dir:
    proj = os.path.dirname(d)
    arch[proj.replace('/', '_').split('_')[-1] + '_srv.a'] = d
    arch[os.path.basename(proj) + '_srv.a'] = d
    arch[proj.replace('/', '_') + '_srv.a'] = d

maps = subprocess.run(['find', tree, '-name', '*.map', '-path', f'*obj_{var}_srv*'],
                      capture_output=True, text=True).stdout.split()
rows = []
for m in sorted(maps):
    mod = os.path.basename(m)[:-4]
    if only and mod not in only:
        continue
    retail = f'{DEPOT}/bms/bin/{mod}.so' if mod == 'server_srv' else f'{DEPOT}/bin/{mod}.so'
    if not os.path.exists(retail):
        continue
    own = os.path.relpath(os.path.dirname(m), tree)
    objs = {os.path.join(own, b) for b in by_dir.get(own, ())}
    txt = open(m, errors='replace').read()
    for a, mem in set(re.findall(r'([^ /()]+\.a)\(([^)]+\.o)\)', txt)):
        d = arch.get(a)
        if d and mem in by_dir[d]:
            objs.add(os.path.join(d, mem))
    if not objs:
        continue
    res = {}
    for side, root in (('base', tree), ('new', tagdir)):
        with tempfile.NamedTemporaryFile(suffix='.json', delete=False) as tf:
            out = tf.name
        subprocess.run([PY, FN, '--quiet', '--no-search', '--json', out, retail] +
                       [os.path.join(root, o) for o in sorted(objs)], capture_output=True)
        r = json.load(open(out)); os.unlink(out)
        res[side] = {x['name']: x for x in r}
    b, n = res['base'], res['new']
    ex = lambda r: [x for x in r.values() if x['status'] == 'exact']
    gain = sorted(k for k in n if n[k]['status'] == 'exact' and b.get(k, {}).get('status') != 'exact')
    lost = sorted(k for k in b if b[k]['status'] == 'exact' and n.get(k, {}).get('status') != 'exact')
    eb, en = ex(b), ex(n)
    rows.append((mod, len(objs), len(eb), len(en), sum(x['size'] for x in eb), sum(x['size'] for x in en), gain, lost))
    print(f'{mod:24s} objs {len(objs):3d}  exact {len(eb)} -> {len(en)} ({len(en) - len(eb):+d})  '
          f'bytes {sum(x["size"] for x in eb)} -> {sum(x["size"] for x in en)}  +{len(gain)} -{len(lost)}', flush=True)
    for k in gain[:40]:
        print('    + ' + k)
    for k in lost[:40]:
        print('    - ' + k)
tf = sum(r[3] - r[2] for r in rows); tb = sum(r[5] - r[4] for r in rows)
print(f'TOTAL functions {tf:+d}, exact bytes {tb:+d}, gained {sum(len(r[6]) for r in rows)}, lost {sum(len(r[7]) for r in rows)}')
