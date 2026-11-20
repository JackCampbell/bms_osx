#!/usr/bin/env python3
"""Retail functions of a stripped module that the round-3 map names but no compiled object defines.

Uncovered (not byte-exact anywhere in the given match results), non-third-party map entries whose
name (clone suffixes stripped) is not a defined function in any given object directory, grouped by
class (or free-function prefix) and sorted by retail bytes. Names any _srv module defines (static
libraries other lanes build) are left out unless --no-srv.

usage: unwritten.py <module> <results.json,...> <objdir> [...] [--min-conf 0.5] [--list N] [--cls REGEX]
                    [--skip 0xlo-0xhi ...]
"""
import argparse, csv, json, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r3names

MAPS = r3names.MAPS
NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
CLONE = re.compile(r'\.(part|isra|constprop|cold|clone)\.\d+.*$')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('module')
    ap.add_argument('results')
    ap.add_argument('objdirs', nargs='+')
    ap.add_argument('--min-conf', type=float, default=0.5)
    ap.add_argument('--list', type=int, default=0)
    ap.add_argument('--cls')
    ap.add_argument('--skip', action='append', default=[], help='retail range lo-hi to ignore (other lanes)')
    ap.add_argument('--no-srv', action='store_true', help="keep names the _srv modules define (static libs)")
    a = ap.parse_args()
    skip = [tuple(int(x, 16) for x in s.split('-')) for s in a.skip]
    srv = set()
    if not a.no_srv:
        d = os.path.join(MAPS, 'srv')
        for f in os.listdir(d):
            if f.endswith('.full.map'):
                for l in open(os.path.join(d, f)):
                    if not l.startswith('#'):
                        srv.add(CLONE.sub('', l.split('\t', 2)[1]))
    third = {int(r['address'], 16) for r in csv.DictReader(open(os.path.join(MAPS, a.module + '.lnx.csv')))
             if r['third_party'] == '1'}
    covered = set()
    for p in a.results.split(','):
        for r in json.load(open(p)):
            if r['status'] == 'exact':
                covered.add(int(r['retail'], 16))
            for x in r.get('found_at') or []:
                covered.add(int(x, 16))
    ours = set()
    objs = [os.path.join(d, f) for d in a.objdirs for f in os.listdir(d) if f.endswith('.o')]
    out = subprocess.run([NM, '--defined-only', '-j'] + objs, capture_output=True, text=True).stdout
    ours = {CLONE.sub('', l.strip()) for l in out.split('\n') if l.strip() and not l.endswith(':')}
    raw = {}
    for ext in ('.lnx.map.r3f', '.lnx.map.r3e', '.lnx.map.r3d', '.lnx.map.r3c', '.lnx.map.r3b', '.lnx.map.r3'):
        mp = os.path.join(MAPS, a.module + ext)
        if os.path.exists(mp):
            break
    for l in open(mp):
        if l.startswith('#'):
            continue
        f = l.rstrip('\n').split('\t')
        raw[int(f[0], 16)] = f[1]
    names = r3names.load(a.module)
    groups = {}
    for addr, (dem, size, conf) in names.items():
        if addr in third or addr in covered or float(conf or 0) < a.min_conf:
            continue
        n = CLONE.sub('', raw[addr])
        if n in ours or n in srv or any(lo <= addr < hi for lo, hi in skip):
            continue
        base = re.sub(r'\(.*$', '', dem)
        cls = base.rsplit('::', 1)[0] if '::' in base else '<free>'
        if a.cls and not re.search(a.cls, cls):
            continue
        groups.setdefault(cls, []).append((size, addr, dem, conf))
    tot = sum(s for g in groups.values() for s, *_ in g)
    print(f'{a.module}: {sum(len(g) for g in groups.values())} unwritten named functions, {tot} bytes')
    for cls, g in sorted(groups.items(), key=lambda kv: -sum(x[0] for x in kv[1])):
        print(f'{sum(x[0] for x in g):7} {len(g):4}  {cls}')
        for s, addr, dem, conf in sorted(g, reverse=True)[:a.list]:
            print(f'          0x{addr:08x} {s:6} {conf:5} {dem}')


if __name__ == '__main__':
    main()
