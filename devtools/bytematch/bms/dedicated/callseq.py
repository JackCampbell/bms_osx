#!/usr/bin/env python3
"""Sequence of direct-call targets in one function: compiled object (relocations) vs retail (map names).

usage: callseq.py <retail.so> <map|-> <obj.o> <symbol> <retail_addr> <retail_size>
Prints both sequences demangled, one per line, for diffing.
"""
import sys, re, subprocess

so, mapf, obj, sym, ra, rs = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], int(sys.argv[5], 16), int(sys.argv[6])
OD = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
names = {}
if mapf != '-':
    for line in open(mapf):
        if line.startswith('0x'):
            a, n = line.split()[:2]
            names[int(a, 16)] = n


def dm(ss):
    return subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(ss), capture_output=True,
                          text=True).stdout.split('\n')


out = subprocess.run([OD, '-dr', '--no-show-raw-insn', f'--disassemble-symbols={sym}', obj], capture_output=True,
                     text=True).stdout
ours, pending = [], False
for line in out.splitlines():
    if re.search(r'\bcalll?\s', line):
        pending = '*' not in line
        if not pending:
            ours.append('<indirect>')
    elif pending and 'R_386_P' in line:
        ours.append(line.split()[-1])
        pending = False
out = subprocess.run([OD, '-d', '--no-show-raw-insn', f'--start-address={ra:#x}', f'--stop-address={ra + rs:#x}', so],
                     capture_output=True, text=True).stdout
theirs = []
for line in out.splitlines():
    m = re.search(r'\bcalll?\s+(\*?)(0x[0-9a-f]+)?\s*(<[^>]*>)?', line)
    if m and 'call' in line:
        if m.group(1) or not m.group(2):
            theirs.append('<indirect>')
        else:
            t = int(m.group(2), 16)
            n = names.get(t) or (m.group(3) or hex(t)).strip('<>')
            theirs.append(re.sub(r'@plt$', '', n))
print('== ours'); print('\n'.join(dm(ours)))
print('== retail'); print('\n'.join(dm(theirs)))
