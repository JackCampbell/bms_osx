#!/usr/bin/env python3
"""List what a render module still lacks, from a name map's point of view.

usage: r3unfound.py <render.sh json> <name map (tab separated)> <our obj dir>... [--lib DIR]... [--top N]
Every map entry is exact or near (claimed by a json row) or unfound. Unfound entries are split into
'lib' (defined by an object under a --lib directory: static libraries owned by other lanes),
'defined' (one of our objects defines the name but nothing claimed the address: wrong label or
matcher miss) and 'unwritten' (no object defines it). Near misses whose code is under half the
retail size are listed as stubs. Sizes are retail bytes.
"""
import sys, json, argparse, subprocess, os, glob, collections

ap = argparse.ArgumentParser()
ap.add_argument('json'); ap.add_argument('map'); ap.add_argument('objdirs', nargs='+')
ap.add_argument('--lib', action='append', default=[]); ap.add_argument('--top', type=int, default=60)
a = ap.parse_args()
NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'


def defined(dirs):
    out = set()
    for d in dirs:
        objs = sorted(glob.glob(os.path.join(d, '*.o')))
        if not objs:
            continue
        r = subprocess.run([NM, '--defined-only', '-j'] + objs, capture_output=True, text=True)
        out.update(l.strip() for l in r.stdout.splitlines() if l.strip() and not l.endswith(':'))
    return out


ours = defined(a.objdirs)
lib = defined(a.lib)
claimed = {}
for r in json.load(open(a.json)):
    if r['retail']:
        claimed[int(r['retail'], 16)] = r
ent = []
for line in open(a.map):
    p = line.rstrip('\n').split('\t')
    if len(p) >= 3 and p[0].startswith('0x'):
        ent.append((int(p[0], 16), p[1], int(p[2]), p[3] if len(p) > 3 else '', p[4] if len(p) > 4 else ''))

groups = collections.defaultdict(list)
stubs = []
for addr, name, size, conf, meth in ent:
    r = claimed.get(addr)
    if r:
        if r['status'] != 'exact' and r['size'] * 2 < size:
            stubs.append((size, addr, name, r['size'], r['obj']))
        continue
    base = name.split('.')[0] if '.part.' in name or '.isra.' in name or '.constprop.' in name else name
    k = 'lib' if (name in lib or base in lib) else 'defined' if (name in ours or base in ours) else 'unwritten'
    groups[k].append((size, addr, name, conf, meth))

for k in ('unwritten', 'defined', 'lib'):
    g = sorted(groups[k], reverse=True)
    print(f'== {k}: {len(g)} functions, {sum(x[0] for x in g)} retail bytes')
    if k == 'lib':
        continue
    for size, addr, name, conf, meth in g[:a.top]:
        print(f'  {addr:#08x} {size:6} {conf:>5} {meth:14} {name[:120]}')
print(f'== stubs (near misses under half the retail size): {len(stubs)}, {sum(s[0] for s in stubs)} retail bytes')
for size, addr, name, osz, obj in sorted(stubs, reverse=True)[:a.top]:
    print(f'  {addr:#08x} {size:6} ours {osz:6} {obj:28} {name[:100]}')
