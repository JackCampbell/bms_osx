#!/usr/bin/env python3
"""Compare GCC clone numbers (.part.N / .isra.N / .constprop.N) of an object with a retail module.

usage: clonenum.py [--span] <retail.so> <obj.o> [...]
For every clone in each object, prints our number and the retail number of the clone with the same
base name and kind (several retail candidates are listed when the base name repeats). Clone numbers
count every clone GCC created in the unit before this one, so a constant offset over a range of
clones points at extra or missing clones (functions, splits, IPA-SRA/IPA-CP copies) before it.
--span also lists every retail clone inside the object's retail address span (from its first to
its last global function found in retail), marking those we don't emit with '!'.
"""
import re, subprocess, sys
from collections import defaultdict

NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
pat = re.compile(r'^(.*)\.(part|isra|constprop)\.(\d+)$')


def syms(path):
    out = []
    for line in subprocess.run([NM, '--defined-only', path], capture_output=True, text=True).stdout.splitlines():
        f = line.split()
        if len(f) == 3 and f[1] in 'tTW':
            out.append((int(f[0], 16), f[1], f[2]))
    return out


def clones(sl):
    out = defaultdict(list)
    for _, _, name in sl:
        m = pat.match(name)
        if m:
            out[(m.group(1), m.group(2))].append(int(m.group(3)))
    return out


args = sys.argv[1:]
span = '--span' in args
args = [a for a in args if a != '--span']
rsyms = syms(args[0])
retail = clones(rsyms)
raddr = {}
for a, _, n in rsyms:
    raddr.setdefault(n, a)
for o in args[1:]:
    osyms = syms(o)
    ours = clones(osyms)
    rows = sorted((n, k, b) for (b, k), ns in ours.items() for n in ns)
    print(f'== {o}: {len(rows)} clones')
    for n, k, b in rows:
        r = sorted(retail.get((b, k), []))
        d = '' if not r else ' '.join(f'{x}({x - n:+d})' for x in r[:4])
        print(f'  {n:4d} {k:9s} retail {d or "-":28s} {b[:110]}')
    if span:
        addrs = [raddr[n] for _, t, n in osyms if t == 'T' and n in raddr]
        if not addrs:
            continue
        lo, hi = min(addrs), max(addrs)
        oursk = {(b, k) for (b, k) in ours}
        print(f'  retail span {lo:#x}-{hi:#x}:')
        for a, _, n in sorted(rsyms):
            m = pat.match(n)
            if lo <= a <= hi and m:
                mark = ' ' if (m.group(1), m.group(2)) in oursk else '!'
                print(f'  {mark} {int(m.group(3)):4d} {m.group(2):9s} {a:#x} {m.group(1)[:110]}')
