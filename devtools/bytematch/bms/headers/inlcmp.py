#!/usr/bin/env python3
"""Per-variant match counts for inlvar.sh output.

usage: inlcmp.py [--json OUT] <retail.so[=map]> <inlvar outdir> [<retail> <outdir> ...]
For each TU and variant, counts the functions that match retail including branch sizes
(jscan.py normalisation) and lists gains and losses against the `base` variant.
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from jscan import load, compare  # noqa: E402


def main():
    args = sys.argv[1:]
    jout = None
    if '--json' in args:
        i = args.index('--json')
        jout = args[i + 1]
        del args[i:i + 2]
    totals, rows, detail = {}, [], {}
    for retail_spec, outdir in zip(args[0::2], args[1::2]):
        retail = load(retail_spec)
        variants = [l.split()[0] for l in open(os.path.join(outdir, 'variants.txt')) if l.strip()]
        tus = sorted(f[:-2] for f in os.listdir(os.path.join(outdir, 'base')) if f.endswith('.o'))
        for tu in tus:
            res = {}
            for v in variants:
                o = os.path.join(outdir, v, tu + '.o')
                if not os.path.exists(o):
                    continue
                funcs = load(o)
                res[v] = {n for n, b in funcs.items() if n in retail and compare(retail[n], b)[0] == 'same'}
                res[v + '#'] = len(funcs)
            if 'base' not in res:
                continue
            base = res['base']
            line = [os.path.basename(outdir), tu, res['base#']]
            complete = all(v in res for v in variants)
            for v in variants:
                if v not in res:
                    line.append(None)
                    continue
                gain, loss = res[v] - base, base - res[v]
                t = totals.setdefault(v, [0, 0, 0, 0])
                if complete:
                    t[0] += len(res[v]); t[1] += len(gain); t[2] += len(loss); t[3] += 1
                line.append((len(res[v]), len(gain), len(loss)))
                if gain or loss:
                    detail.setdefault(v, []).append((tu, sorted(gain), sorted(loss)))
            rows.append(line)
    variants = list(totals)
    print('%-14s %-28s %5s ' % ('set', 'TU', 'funcs') + ' '.join('%-13s' % v for v in variants))
    for r in rows:
        cells = ['%4d +%-3d -%-3d' % c if c else '      -      ' for c in r[3:]]
        print('%-14s %-28s %5d ' % (r[0], r[1], r[2]) + ' '.join(cells))
    print('%-14s %-28s %5s ' % ('', 'TOTAL (TUs with every variant: %d)' % totals['base'][3], '')
          + ' '.join('%4d +%-3d -%-3d' % tuple(totals[v][:3]) for v in variants))
    if jout:
        json.dump({'rows': rows, 'totals': totals, 'detail': detail}, open(jout, 'w'), indent=0)


if __name__ == '__main__':
    main()
