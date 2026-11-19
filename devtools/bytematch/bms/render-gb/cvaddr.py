#!/usr/bin/env python3
"""Map ConVar (and ConVarRef/CShaderParam) object addresses to names in every retail
stdshader_dx9 static initializer.

usage: cvaddr.py [lo hi]    prints "0xADDR ctor name default" for each constructor call
(objects between lo and hi only, if given).
"""
import os, re, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'render'))
from rdis import Mod
from params import init_functions
import capstone

M = Mod('stdshader_dx9')
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
lo, hi = (int(sys.argv[1], 16), int(sys.argv[2], 16)) if len(sys.argv) > 2 else (0, 1 << 32)


def cstr(a):
    d = M.describe(a) if a else None
    return d if d and d.startswith("'") else (hex(a) if a else '?')


for ad, name, size in init_functions(M):
    regs, stack = {}, {}
    for ins in cs.disasm(M.read(ad, size), ad):
        op = ins.op_str
        m = re.match(r'(\w+), \[ebx ([+-]) 0x([0-9a-f]+)\]$', op)
        if ins.mnemonic == 'lea' and m:
            regs[m.group(1)] = M.got + int(m.group(3), 16) * (1 if m.group(2) == '+' else -1)
            continue
        m = re.match(r'dword ptr \[esp(?: \+ (0x[0-9a-f]+|\d+))?\], (\w+)$', op)
        if ins.mnemonic == 'mov' and m:
            stack[int(m.group(1), 0) if m.group(1) else 0] = regs.get(m.group(2))
            continue
        if ins.mnemonic == 'call':
            try:
                t = int(op, 16)
            except ValueError:
                continue
            n = M.names.get(t) or M.plt.get(t) or ''
            if 'ConVar' in n:
                obj = stack.get(0)
                if obj and lo <= obj < hi:
                    print(f'{obj:#x} {n.split("C")[0] or n[:12]} {cstr(stack.get(4))} {cstr(stack.get(8))}  [{name}]')
            stack = {}
