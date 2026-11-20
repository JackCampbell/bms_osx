#!/usr/bin/env python3
"""Source lines of GCC's unsigned-int-to-float sequences (shr reg, 16 / two cvtsi2ss / mulss 65536 / addss)
in the Draw* functions of an object built with -g (one.sh with DUMP=-g). Retail converts most such values as
signed ints, so each hit is a value whose source type should be int rather than bool or unsigned.

usage: uconv.py <obj.o> [symbol regex]
"""
import sys, re, subprocess

LLVM = '/opt/homebrew/opt/llvm/bin'
obj = sys.argv[1]
rx = re.compile(sys.argv[2] if len(sys.argv) > 2 else 'Draw')
out = subprocess.run([f'{LLVM}/llvm-objdump', '-d', '-l', '--no-show-raw-insn', '-M', 'intel', obj],
                     capture_output=True, text=True).stdout
fn = None
line = None
pend = []
for l in out.split('\n'):
    m = re.match(r'^[0-9a-f]+ <(.*)>:', l)
    if m:
        fn = m.group(1) if rx.search(m.group(1)) else None
        pend = []
        continue
    if fn is None:
        continue
    m = re.match(r'^; (\S+:\d+)', l)
    if m:
        line = m.group(1)
        continue
    m = re.match(r'\s+([0-9a-f]+):\s+(\w+)\s+(.*)', l)
    if not m:
        continue
    a, mn, op = m.groups()
    if mn == 'shr' and op.endswith(', 0x10'):
        pend.append([a, op.split(',')[0], line, 3])
        continue
    for p in pend:
        if mn == 'cvtsi2ss' and op.endswith(', ' + p[1]):
            print(f'{fn[:40]:40} {p[0]:>6} {p[2]}')
            p[3] = 0
        p[3] -= 1
    pend = [p for p in pend if p[3] > 0]
