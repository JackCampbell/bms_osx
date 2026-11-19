#!/usr/bin/env python3
"""Compare GCC clone numbers (.part.N / .isra.N / .constprop.N) of an object with a retail module.

usage: clonenum.py <retail.so> <obj.o> [...]
For every clone in each object, prints our number and the retail number of the clone with the same
base name and kind (several retail candidates are listed when the base name repeats). Clone numbers
count every clone GCC created in the unit before this one, so a constant offset over a range of
clones points at extra or missing clones (functions, splits, IPA-SRA/IPA-CP copies) before it.
"""
import re, subprocess, sys
from collections import defaultdict

NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
pat = re.compile(r'^(.*)\.(part|isra|constprop)\.(\d+)$')


def clones(path):
    out = defaultdict(list)
    for line in subprocess.run([NM, path], capture_output=True, text=True).stdout.splitlines():
        name = line.split()[-1]
        m = pat.match(name)
        if m:
            out[(m.group(1), m.group(2))].append(int(m.group(3)))
    return out


retail = clones(sys.argv[1])
for o in sys.argv[2:]:
    ours = clones(o)
    rows = sorted((n, k, b) for (b, k), ns in ours.items() for n in ns)
    print(f'== {o}: {len(rows)} clones')
    for n, k, b in rows:
        r = sorted(retail.get((b, k), []))
        d = '' if not r else ' '.join(f'{x}({x - n:+d})' for x in r[:4])
        print(f'  {n:4d} {k:9s} retail {d or "-":28s} {b[:110]}')
