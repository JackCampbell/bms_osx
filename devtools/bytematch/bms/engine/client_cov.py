#!/usr/bin/env python3
"""Client engine.so summary from an fnmatch_named.py result (run with --retail-map and search).

usage: client_cov.py res.json [--mak engine/engine_linux32.mak] [--link <manifest-engine link file>]

Because round-2 name maps take some engine.so names from our own compiled objects, the named
exact rate is partly circular (COMMON.md). This prints, in order:
  found      compiled functions byte-exact anywhere in retail engine.so (name-independent)
  coverage   bytes of found functions over the retail bytes of the engine project's own objects
             (the manifest-engine lane's engine.so placement, restricted to the makefile's files)
  named      named-exact functions and bytes, all names and high-confidence (>= 0.9) names
and the same split for client-only objects (files not in the /dedicated list).
"""
import argparse, json, os, re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))


def makefile_files(mak):
    txt = open(mak).read()
    out = set()
    for m in re.finditer(r'^\s+(\S+\.cpp)\s*\\?$', txt, re.M):
        p = os.path.normpath(os.path.join('engine', m.group(1)))
        out.add(p)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('res')
    ap.add_argument('--mak', default=os.path.join(ROOT, 'engine', 'engine_linux32.mak'))
    ap.add_argument('--link', default=os.path.join(ROOT, 'devtools/bytematch/bms/manifest-engine/link/engine.so.txt'))
    a = ap.parse_args()
    files = makefile_files(a.mak)
    own = {}
    for line in open(a.link):
        f = line.split()
        if line.startswith('#') or len(f) < 7:
            continue
        if f[0] in files:
            own[os.path.splitext(os.path.basename(f[0]))[0]] = (int(f[5]), f[2] == 'C')
    rows = json.load(open(a.res))
    den = sum(b for b, _ in own.values())
    cden = sum(b for b, c in own.values() if c)

    def summary(rs, d, label):
        fnd = [r for r in rs if r['found']]
        fb = sum(r['size'] for r in fnd)
        named = [r for r in rs if r['status'] != 'unnamed']
        ex = [r for r in named if r['status'] == 'exact']
        hi = [r for r in named if (r['conf'] or 0) >= 0.9]
        he = [r for r in hi if r['status'] == 'exact']
        nb = sum(r['size'] for r in named) or 1
        eb = sum(r['size'] for r in ex)
        print(f"{label}: found {len(fnd)}/{len(rs)} ({100*len(fnd)/max(1,len(rs)):.1f}%), "
              f"coverage {fb}/{d} retail bytes ({100*fb/max(1,d):.1f}%); "
              f"named exact {len(ex)}/{len(named)} ({100*len(ex)/max(1,len(named)):.1f}%, "
              f"{100*eb/nb:.1f}% bytes); high-conf {len(he)}/{len(hi)} ({100*len(he)/max(1,len(hi)):.1f}%)")

    summary(rows, den, 'engine.so')
    summary([r for r in rows if own.get(r['obj'][:-2], (0, False))[1]], cden, 'client-only')


if __name__ == '__main__':
    main()
