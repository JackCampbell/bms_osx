#!/usr/bin/env python3
"""Annotate GOT-relative string references (lea reg, [ebx +/- off]) in a retail address range.

usage: rstr.py <module.so> <lo> <hi>
The GOT base is taken from the first `add ebx, imm` that follows a get_pc_thunk call.
"""
import sys, re, subprocess
from elftools.elf.elffile import ELFFile

so, lo, hi = sys.argv[1], sys.argv[2], sys.argv[3]
e = ELFFile(open(so, 'rb'))
segs = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] == 'SHT_PROGBITS']


def cstr(a):
    for b, d in segs:
        if b <= a < b + len(d):
            end = d.find(b'\0', a - b)
            s = d[a - b:end]
            if s and all(32 <= c < 127 or c in (9, 10) for c in s):
                return s.decode()
    return None


out = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-objdump', '-d', '-C', '--no-show-raw-insn', '--x86-asm-syntax=intel',
                      f'--start-address={lo}', f'--stop-address={hi}', so], capture_output=True, text=True).stdout
got, after_thunk = None, False
for line in out.splitlines():
    m = re.match(r'\s*([0-9a-f]+):\s+(.*)', line)
    if not m:
        continue
    addr, ins = int(m.group(1), 16), m.group(2)
    if ins.startswith('call') and (got is None or 'get_pc_thunk.bx' in ins):
        after_thunk = addr + 5
        if 'get_pc_thunk.bx' in ins:
            continue
    m2 = re.match(r'add\s+ebx, (0x[0-9a-f]+)', ins)
    if after_thunk and m2:
        got = after_thunk + int(m2.group(1), 16)
        after_thunk = False
        continue
    if not ins.startswith('call'):
        after_thunk = False
    m3 = re.search(r'\[ebx ([+-]) (0x[0-9a-f]+)\]', ins)
    if got and m3 and ins.startswith('lea'):
        a = got + (1 if m3.group(1) == '+' else -1) * int(m3.group(2), 16)
        s = cstr(a)
        if s is not None:
            print(f"{addr:#x}  {s!r}")
    elif ins.startswith('call') and '<' in ins:
        print(f"{addr:#x}  call {ins.split('<', 1)[1].rstrip('>')[:90]}")
