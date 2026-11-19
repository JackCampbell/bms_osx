#!/usr/bin/env python3
"""Compare compiled objects with their retail TUs (server manifest): functions retail has that ours lacks,
per-function size differences, and ours-only functions.
usage: tusize.py [--ratio R] [--min BYTES] [--summary] <obj.o> [...]
  --summary   one line per object: retail bytes, ours bytes (same names), missing count/bytes, stub-like count
  --ratio R   flag functions whose size is below R x retail (default 0.6) as stub-like
Matching is by mangled name; the TU is the manifest entry whose basename equals the object's."""
import argparse, json, os, re, subprocess

SRC = os.path.abspath(os.path.join(os.path.dirname(__file__), '../../../..'))
MAN = os.path.join(SRC, 'devtools/bytematch/bms/manifest-server/server.manifest.json')
NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'

ap = argparse.ArgumentParser()
ap.add_argument('objs', nargs='+')
ap.add_argument('--ratio', type=float, default=0.6)
ap.add_argument('--min', type=int, default=0)
ap.add_argument('--summary', action='store_true')
a = ap.parse_args()

man = json.load(open(MAN))
fi = {k: i for i, k in enumerate(man['function_fields'])}
bytu = {}
for tu in man['tus']:
    if tu.get('basename'):
        bytu.setdefault(os.path.splitext(tu['basename'])[0], []).append(tu)


def clean(n):
    return re.sub(r'\.(part|isra|constprop)\.\d+', '', n)


for obj in a.objs:
    base = os.path.splitext(os.path.basename(obj))[0]
    tus = bytu.get(base)
    if not tus:
        print(f'{base}: no retail TU'); continue
    rf = {}
    for tu in tus:
        for f in tu['functions']:
            n = clean(f[fi['name']])
            old = rf.get(n)
            rf[n] = (old[0] if old else f[fi['srv']], f[fi['size']] + (old[1] if old else 0), f[fi['phase']])
    of = {}
    out = subprocess.run([NM, '-S', obj], capture_output=True, text=True).stdout
    for ln in out.splitlines():
        p = ln.split()
        if len(p) == 4 and p[2] in 'tTwW':
            of[clean(p[3])] = of.get(clean(p[3]), 0) + int(p[1], 16)
    missing = [(n, v) for n, v in rf.items() if n not in of and v[2] == 'text']
    stubs = [(n, of[n], v[1]) for n, v in rf.items() if n in of and of[n] < a.ratio * v[1] and v[1] - of[n] >= a.min]
    if a.summary:
        rb = sum(v[1] for n, v in rf.items() if n in of)
        ob = sum(of[n] for n in rf if n in of)
        print('%-40s retail %7d ours %7d (%.2f)  missing %3d fn %6d B  stub-like %3d (%d B short)' % (
            base, rb, ob, ob / rb if rb else 0, len(missing), sum(v[1] for _, v in missing), len(stubs),
            sum(r - o for _, o, r in stubs)))
        continue
    print(f'== {base}')
    for n, v in sorted(missing, key=lambda x: x[1][0]):
        print('  missing %x %5d %s' % (v[0], v[1], n))
    for n, v in sorted(rf.items(), key=lambda x: x[1][0]):
        if n in of and of[n] != v[1] and abs(of[n] - v[1]) >= a.min:
            tag = 'STUB?' if of[n] < a.ratio * v[1] else ''
            print('  size    %x ours %5d retail %5d %+5d %s %s' % (v[0], of[n], v[1], of[n] - v[1], tag, n))
    extra = [n for n in of if n not in rf and not n.startswith('_ZN11CBaseEntity') and not n.startswith('__tcf')]
    print('  ours-only (not in retail TU):', len(extra))
    for n in extra[:30]:
        print('   ', of[n], n)
