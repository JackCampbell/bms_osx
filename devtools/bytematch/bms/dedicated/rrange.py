#!/usr/bin/env python3
"""List retail functions (demangled) in an address range, from llvm-nm -n -S output or a map.

usage: rrange.py <nm.txt|map> <lo> <hi> [regex]
"""
import sys, re, subprocess

src, lo, hi = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
pat = re.compile(sys.argv[4]) if len(sys.argv) > 4 else None
rows = []
for line in open(src):
    if line.startswith('#') or not line.strip():
        continue
    p = line.split()
    if len(p) >= 4 and len(p[1]) == 8 and p[2] in 'tTwW':
        a, s, n = int(p[0], 16), int(p[1], 16), p[3]
    elif p[0].startswith('0x'):
        a, n, s = int(p[0], 16), p[1], int(p[2])
    else:
        continue
    if lo <= a < hi:
        rows.append((a, s, n))
dem = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(n for _, _, n in rows),
                     capture_output=True, text=True).stdout.split('\n')
for (a, s, n), d in zip(rows, dem):
    if pat is None or pat.search(d):
        print(f"{a:#08x} {s:6} {d[:160]}")
