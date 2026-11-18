#!/usr/bin/env python3
"""Retail engine_srv functions with no same-named function in our objects, per source file.

usage: missing.py <res.json> [--manifest engine.manifest.json] [--file REGEX] [--name REGEX]

The manifest (bms-manifest-engine lane) places every retail function in a source file;
names come from the retail .symtab. A function is "missing" when none of our objects
defines that symbol: Crowbar additions, renamed or re-signatured functions, or code that
our build inlines/omits.
"""
import json, re, argparse, subprocess, collections

DEF_MANIFEST = '/Volumes/Storage/sco/bms-survey/engine-scratch/engine.manifest.json'


def demangle(names):
    out = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout
    return out.split('\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('res')
    ap.add_argument('--manifest', default=DEF_MANIFEST)
    ap.add_argument('--file')
    ap.add_argument('--name')
    a = ap.parse_args()
    ours = {r['name'] for r in json.load(open(a.res))}
    man = json.load(open(a.manifest))
    fp = re.compile(a.file) if a.file else None
    total = collections.Counter()
    for o in man['objects']:
        if fp and not fp.search(o['path'] or ''):
            continue
        if o.get('third_party'):
            continue
        miss = [f for f in o['functions'] if f[2] not in ours and not f[2].startswith('_GLOBAL__')]
        if a.name:
            np = re.compile(a.name)
            miss = [f for f in miss if np.search(f[2])]
        if not miss:
            continue
        total['files'] += 1
        total['fns'] += len(miss)
        total['bytes'] += sum(f[1] for f in miss)
        dm = demangle([f[2] for f in miss])
        print(f"{o['path']} ({o['cls']}): {len(miss)} fns, {sum(f[1] for f in miss)} B")
        for f, d in zip(miss, dm):
            print(f"    {f[0]} {f[1]:6} {d}")
    print(f"total: {total['fns']} functions, {total['bytes']} bytes in {total['files']} files")


if __name__ == '__main__':
    main()
