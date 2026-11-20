#!/usr/bin/env python3
"""Strict exact-function counts per cvvar.sh variant, gains and losses against `base`.

usage: cvcmp.py [--json OUT] <matcher linux dir> <label> <retail.so[=map]> <outdir> [<label> <retail> <outdir> ...]
Runs fnmatch_named.py (target and literal checks on) on <outdir>/<variant>/ for every variant
directory, counting only TUs every variant has.
"""
import json
import os
import subprocess
import sys
import tempfile


def score(matcher, retail, objs):
    so, _, rmap = retail.partition('=')
    with tempfile.TemporaryDirectory() as d:
        for o in objs:
            os.symlink(o, os.path.join(d, os.path.basename(o)))
        j = os.path.join(d, 'r.json')
        cmd = [sys.executable, os.path.join(matcher, 'fnmatch_named.py'), '--quiet', '--no-search',
               '--linked', 'none', '--json', j, so, d]
        if rmap:
            cmd[3:3] = ['--retail-map', rmap]
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
        r = json.load(open(j))
    return {(x['obj'], x['name']) for x in r if x['status'] == 'exact'}, len(r)


def main():
    a = sys.argv[1:]
    jout = None
    if a[0] == '--json':
        jout, a = a[1], a[2:]
    matcher, a = a[0], a[1:]
    out = {}
    for label, retail, outdir in zip(a[0::3], a[1::3], a[2::3]):
        vs = sorted(v for v in os.listdir(outdir) if os.path.isdir(os.path.join(outdir, v)))
        have = {v: {f for f in os.listdir(os.path.join(outdir, v)) if f.endswith('.o')} for v in vs}
        tus = sorted(have['base'])
        res = {v: score(matcher, retail, [os.path.join(outdir, v, t) for t in sorted(have[v] & have['base'])])
               for v in vs if have[v] & have['base']}
        base_all, n = res['base']
        print(f'{label:10s} {len(tus)} TUs, {n} functions; base exact {len(base_all)}')
        row = {'tus': tus, 'functions': n, 'base': len(base_all)}
        for v in vs:
            if v == 'base' or v not in res:
                continue
            ex = res[v][0]
            base = base_all
            if not have[v] >= have['base']:
                base = score(matcher, retail, [os.path.join(outdir, 'base', t) for t in sorted(have[v] & have['base'])])[0]
            g, l = sorted(ex - base), sorted(base - ex)
            sub = '' if have[v] >= have['base'] else f' ({len(have[v] & have["base"])} TUs, base {len(base)})'
            print(f'  {v:6s} exact {len(ex)}  +{len(g)} -{len(l)}  net {len(g) - len(l):+d}{sub}')
            for tag, lst in (('+', g), ('-', l)):
                for o, nm in lst:
                    print(f'      {tag} {o}: {nm}')
            row[v] = {'exact': len(ex), 'gained': g, 'lost': l}
        out[label] = row
    if jout:
        json.dump(out, open(jout, 'w'), indent=1)


if __name__ == '__main__':
    main()
