#!/usr/bin/env python3
"""Lane total over the file list: exact functions/bytes per retail TU from the tu.sh JSONs.

usage: metric.py [--list FILE] [--dir JSONDIR]      (default list: files.txt, the lane's current TUs: the brief minus the
                                     SPLIT.md releases, plus the three TUs taken from cb-npc1-r2 at 03:40)
Reads obj_logs/npc2/<tu>.json (written by tu.sh); TUs without a JSON count as unmatched.
Startup functions (_GLOBAL__sub_I_*) are excluded, as in fnlist.py.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
MANIFEST = os.path.join(HERE, '..', 'manifest-server', 'server.manifest.json')
LIST = os.path.join(HERE, 'files.txt')
# Functions the manifest places in a TU of this lane that retail compiled elsewhere: the snark grenade item and
# HECU COMDATs right after the mortar's code are npc_grunt_snark_grenade.cpp's (cb-npc1; the manifest gives that
# TU only its static initializer).
EXCLUDE = {
    'npc_gonarcMortar.cpp': ('CItem_SnarkGrenade', 'HazardousEnvironmentCombatUnit'),
}


def main():
    lst = LIST
    if '--list' in sys.argv:
        lst = sys.argv[sys.argv.index('--list') + 1]
    jdir = os.path.join(TREE, 'obj_logs', 'npc2')
    if '--dir' in sys.argv:
        jdir = sys.argv[sys.argv.index('--dir') + 1]
    names = [os.path.basename(l.strip()) for l in open(lst) if l.strip()]
    d = json.load(open(MANIFEST))
    ff = d['function_fields']
    tus = {t['basename']: t for t in d['tus']}
    tot = [0, 0, 0, 0]
    whole = []
    for n in names:
        fs = [dict(zip(ff, f)) for f in tus[n]['functions']]
        fs = [f for f in fs if f['kind'] != 'startup'
              and not any(x in (f['dem'] or f['name']) for x in EXCLUDE.get(n, ()))]
        js = os.path.join(jdir, n[:-4] + '.json')
        st = {r['name']: r['status'] for r in json.load(open(js))} if os.path.exists(js) else {}
        ex = [f for f in fs if st.get(f['name']) == 'exact']
        nb, eb = sum(f['size'] for f in fs), sum(f['size'] for f in ex)
        tot[0] += len(ex); tot[1] += len(fs); tot[2] += eb; tot[3] += nb
        if fs and len(ex) == len(fs):
            whole.append(n)
        if st:
            print(f'  {n:28} {len(ex):4}/{len(fs):<4} {eb:7}/{nb:<7}')
    print(f'lane: {tot[0]}/{tot[1]} fns ({100 * tot[0] / tot[1]:.1f}%), '
          f'{tot[2]}/{tot[3]} bytes ({100 * tot[2] / tot[3]:.1f}%), '
          f'whole-TU exact {len(whole)}: {" ".join(whole)}')


if __name__ == '__main__':
    main()
