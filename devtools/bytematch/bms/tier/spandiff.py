#!/usr/bin/env python3
"""Functions in an object's retail address span that the object doesn't define, and the reverse.

usage: spandiff.py <retail.so> <obj.o>
The span runs from the first to the last of the object's global functions found in retail. Clone
suffixes are compared without their numbers. Retail-only names point at code the TU emits in retail
but not here (an inline function kept out of line, a template instantiated, a clone); object-only
names are functions we emit that retail inlined or never instantiated (COMDAT copies retail took
from an earlier TU also show up here).
"""
import re, subprocess, sys

NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
CF = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'
num = re.compile(r'\.(part|isra|constprop)\.\d+')


def syms(path):
    out = []
    for line in subprocess.run([NM, '-S', '--defined-only', path], capture_output=True, text=True).stdout.splitlines():
        f = line.split()
        if len(f) == 4 and f[2] in 'tTW':
            out.append((int(f[0], 16), int(f[1], 16), f[2], f[3]))
    return out


def dem(names):
    if not names:
        return {}
    r = subprocess.run([CF], input='\n'.join(names), capture_output=True, text=True).stdout.splitlines()
    return dict(zip(names, r))


rs, os_ = syms(sys.argv[1]), syms(sys.argv[2])
raddr = {}
for a, s, t, n in rs:
    raddr.setdefault(n, a)
addrs = sorted(raddr[n] for a, s, t, n in os_ if t == 'T' and n in raddr and not n.startswith('__x86'))
# the run of addresses around the median, split at gaps over 64 KB (drops names retail has elsewhere)
mid = len(addrs) // 2
i = mid
while i > 0 and addrs[i] - addrs[i - 1] < 0x10000:
    i -= 1
j = mid
while j < len(addrs) - 1 and addrs[j + 1] - addrs[j] < 0x10000:
    j += 1
lo, hi = addrs[i], addrs[j]
ours = {num.sub(r'.\1', n) for a, s, t, n in os_}
span = [(a, s, n) for a, s, t, n in rs if lo <= a <= hi and not n.startswith(('__x86.get_pc_thunk', '.L'))]
rnames = {num.sub(r'.\1', n) for a, s, n in span}
ronly = [(a, s, n) for a, s, n in span if num.sub(r'.\1', n) not in ours]
oonly = sorted({(s, n) for a, s, t, n in os_ if num.sub(r'.\1', n) not in rnames}, key=lambda x: x[1])
d = dem([n for _, _, n in ronly] + [n for _, n in oonly])
print(f'retail span {lo:#x}-{hi:#x}: {len(span)} functions; ours {len(os_)}')
print(f'-- retail only ({len(ronly)})')
for a, s, n in ronly:
    print(f'  {a:#x} {s:6d} {d[n][:150]}')
print(f'-- object only ({len(oonly)})')
for s, n in oonly:
    print(f'  {s:6d} {d[n][:150]}')
