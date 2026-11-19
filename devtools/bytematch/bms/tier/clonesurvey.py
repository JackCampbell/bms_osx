#!/usr/bin/env python3
"""Tree-wide survey of GCC clone-number offsets against retail.

usage: clonesurvey.py <tree> <variant> [module ...] > out.tsv
For every _srv module linked in <tree> (link maps obj_<variant>_srv*/<m>.map), every object in the
module's own object dir is compared with the retail module: each of our clones is paired with the
retail clone of the same base name and kind inside the object's retail address span (first to last
global function). Prints one row per object: module, object, number of paired clones, and the
"ournum:offset" list. A constant non-zero offset after some clone number means retail created
that many more (or fewer) clones earlier in the unit.
"""
import os, re, subprocess, sys
from bisect import bisect_left, bisect_right

NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
DEPOT = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286'
pat = re.compile(r'^(.*)\.(part|isra|constprop)\.(\d+)$')


def syms(path):
    out = []
    for line in subprocess.run([NM, '--defined-only', path], capture_output=True, text=True).stdout.splitlines():
        f = line.split()
        if len(f) == 3 and f[1] in 'tTW':
            out.append((int(f[0], 16), f[1], f[2]))
    return out


tree, var = sys.argv[1:3]
only = set(sys.argv[3:])
maps = subprocess.run(['find', tree, '-name', '*.map', '-path', f'*obj_{var}_srv*'],
                      capture_output=True, text=True).stdout.split()
for m in sorted(maps):
    mod = os.path.basename(m)[:-4]
    if only and mod not in only:
        continue
    retail = f'{DEPOT}/bms/bin/{mod}.so' if mod == 'server_srv' else f'{DEPOT}/bin/{mod}.so'
    if not os.path.exists(retail):
        continue
    rs = sorted(syms(retail))
    raddr = {}
    for a, _, n in rs:
        raddr.setdefault(n, a)
    rclones = [(a, pat.match(n)) for a, _, n in rs if pat.match(n)]
    rkeys = [a for a, _ in rclones]
    d = os.path.dirname(m)
    for o in sorted(f for f in os.listdir(d) if f.endswith('.o')):
        os_ = syms(os.path.join(d, o))
        addrs = [raddr[n] for _, t, n in os_ if t == 'T' and n in raddr and not n.startswith('__x86')]
        if not addrs:
            continue
        lo, hi = min(addrs), max(addrs)
        win = rclones[bisect_left(rkeys, lo):bisect_right(rkeys, hi)]
        rmap = {}
        for _, mm in win:
            rmap.setdefault((mm.group(1), mm.group(2)), []).append(int(mm.group(3)))
        pairs = []
        for _, _, n in os_:
            mm = pat.match(n)
            if not mm:
                continue
            r = rmap.get((mm.group(1), mm.group(2)))
            if r and len(r) == 1:
                pairs.append((int(mm.group(3)), r[0] - int(mm.group(3))))
        pairs.sort()
        if pairs:
            print(f'{mod}\t{o}\t{len(pairs)}\t' + ' '.join(f'{a}:{b:+d}' for a, b in pairs))
