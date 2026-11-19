#!/usr/bin/env python3
"""Instruction diff of one function: our object file vs the retail .so.

usage: fndiff.py <ours.o> <retail.so> <mangled_name> [context]
Addresses, displacements to relocated targets and branch targets are normalized so the diff
shows instruction-shape differences (register allocation, scheduling, missing/extra code).
"""
import difflib
import re
import subprocess
import sys

OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'


def dis(path, name):
    out = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', '--no-leading-addr',
                          '--x86-asm-syntax=intel', '--disassemble-symbols=' + name, path],
                         capture_output=True, text=True).stdout
    lines = []
    started = False
    for l in out.split('\n'):
        if l.endswith('>:'):
            started = True
            continue
        if not started or not l.strip():
            continue
        l = l.split('#')[0].split('<')[0].strip()
        l = re.sub(r'\s+', ' ', l)
        l = re.sub(r'^(j\w+|call) 0x[0-9a-f]+', r'\1 X', l)
        l = re.sub(r'\b0x[0-9a-f]{4,}\b', 'K', l)
        lines.append(l)
    return lines


def main():
    ours, retail, name = sys.argv[1:4]
    ctx = int(sys.argv[4]) if len(sys.argv) > 4 else 2
    a, b = dis(ours, name), dis(retail, name)
    print('ours %d insns, retail %d insns' % (len(a), len(b)))
    for l in difflib.unified_diff(a, b, 'ours', 'retail', lineterm='', n=ctx):
        print(l)


if __name__ == '__main__':
    main()
