#!/usr/bin/env python3
"""Retail coverage of a module's own source files: how many of the retail functions that the
manifest-engine lane assigns to the module's own objects (origin "module", i.e. not tier1/
mathlib/... libraries) are byte-exact in a fnmatch_named.py result.

usage: coverage.py <module> <result.json> [-v]
  manifest: /Volumes/Storage/sco/bms-survey/manifest-engine-scratch/manifests/<module>.manifest.full.json
  -v lists per-file counts.
"""
import sys, json, collections

MAN = '/Volumes/Storage/sco/bms-survey/manifest-engine-scratch/manifests/{}.manifest.full.json'


def main():
    mod, res = sys.argv[1], sys.argv[2]
    verbose = '-v' in sys.argv
    man = json.load(open(MAN.format(mod)))
    exact = {int(r['retail'], 16) for r in json.load(open(res)) if r['status'] == 'exact' and r['retail']}
    tot = collections.Counter()
    per = []
    for o in man['objects']:
        if o.get('origin') != 'module' or o.get('third_party'):
            continue
        fns = [f for f in o['functions'] if f.get('size')]
        n = len(fns); b = sum(f['size'] for f in fns)
        en = [f for f in fns if int(f['srv'], 16) in exact]
        eb = sum(f['size'] for f in en)
        tot.update(n=n, b=b, en=len(en), eb=eb)
        per.append((o['path'], o.get('cls'), n, len(en), b, eb))
    pct = lambda x, y: 100.0 * x / y if y else 0.0
    print(f"{mod}: own-file retail functions {tot['en']}/{tot['n']} ({pct(tot['en'], tot['n']):.1f}%), "
          f"bytes {tot['eb']}/{tot['b']} ({pct(tot['eb'], tot['b']):.1f}%)")
    if verbose:
        for p, c, n, en, b, eb in per:
            print(f"   {p:52} {c or '':26} {en:4}/{n:<4} {pct(eb, b):6.1f}% bytes")


if __name__ == '__main__':
    main()
