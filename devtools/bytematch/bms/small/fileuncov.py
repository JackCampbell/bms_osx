#!/usr/bin/env python3
"""List the retail functions the manifest-engine lane assigns to some source files that are not
byte-exact in a fnmatch_named.py result (missing from our objects, or different).

usage: fileuncov.py <module> <result.json> <path-substring> [...]
"""
import json
import subprocess
import sys

MAN = '/Volumes/Storage/sco/bms-survey/manifest-engine-scratch/manifests/{}.manifest.full.json'


def main():
    mod, res, pats = sys.argv[1], sys.argv[2], sys.argv[3:]
    man = json.load(open(MAN.format(mod)))
    st = {int(r['retail'], 16): r['status'] for r in json.load(open(res)) if r.get('retail')}
    rows = []
    for o in man['objects']:
        if not any(p in (o['path'] or '') for p in pats):
            continue
        for f in o['functions']:
            if not f.get('size'):
                continue
            a = int(f['srv'], 16)
            s = st.get(a, 'absent')
            if s != 'exact':
                rows.append((o['path'], a, f['size'], s, f['name']))
    names = [r[4] for r in rows]
    dm = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names),
                        capture_output=True, text=True).stdout.split('\n')
    for (p, a, sz, s, n), d in zip(rows, dm):
        print(f"{p:36} {a:#8x} {sz:6} {s:10} {d}")
    print(f"{len(rows)} functions, {sum(r[2] for r in rows)} bytes")


if __name__ == '__main__':
    main()
