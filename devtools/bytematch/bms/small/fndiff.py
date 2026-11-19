#!/usr/bin/env python3
"""Instruction diff of one function: our object file vs the retail .so.

usage: fndiff.py <ours.o> <retail.so> <mangled_name> [context]
Addresses, displacements to relocated targets and branch targets are normalized so the diff
shows instruction-shape differences (register allocation, scheduling, missing/extra code).
Disassembles the symbol's address range, so local labels inside the function (jump tables)
don't cut it short.
"""
import difflib
import re
import subprocess
import sys

OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
READELF = '/opt/homebrew/opt/llvm/bin/llvm-readelf'


def symrange(path, name):
    out = subprocess.run([READELF, '-sW', path], capture_output=True, text=True).stdout
    for l in out.split('\n'):
        f = l.split()
        if len(f) >= 8 and f[7] == name and f[3] == 'FUNC':
            return int(f[1], 16), int(f[2], 0), f[6]
    raise SystemExit('%s: no symbol %s' % (path, name))


def dis(path, name):
    start, size, shndx = symrange(path, name)
    args = [OBJDUMP, '-d', '--no-show-raw-insn', '--no-leading-addr', '--x86-asm-syntax=intel',
            '--start-address=%#x' % start, '--stop-address=%#x' % (start + size), path]
    if path.endswith('.o'):
        out = subprocess.run([READELF, '-SW', path], capture_output=True, text=True).stdout
        for l in out.split('\n'):
            m = re.match(r'\s*\[\s*(\d+)\]\s+(\S+)', l)
            if m and m.group(1) == shndx:
                args[1:1] = ['-j', m.group(2)]
    out = subprocess.run(args, capture_output=True, text=True).stdout
    lines = []
    for l in out.split('\n'):
        if l.endswith(':') or not l.strip() or l.startswith('Disassembly') or 'file format' in l:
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
