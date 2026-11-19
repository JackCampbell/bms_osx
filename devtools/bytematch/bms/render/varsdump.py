#!/usr/bin/env python3
"""Recover a shader "Vars_t" struct layout (VertexLitGeneric_DX9_Vars_t and friends) from a retail
function that builds one on the stack: the constructor memsets it to 0xFF (rep stosd), then the
inlined SetupVars stores param indices into it. Param indices are read from the CShaderParam
objects' m_Index slots, named here from every static initializer in the module.

usage: varsdump.py -m dx9 <symbol regex>      -> size and offset: param per field
"""
import sys, os, re, argparse, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdis import Mod, LIB, demangle
from params import init_functions
import capstone

STD = ['FLAGS', 'FLAGS_DEFINED', 'FLAGS2', 'FLAGS_DEFINED2', 'COLOR', 'ALPHA', 'BASETEXTURE', 'FRAME',
       'BASETEXTURETRANSFORM', 'FLASHLIGHTTEXTURE', 'FLASHLIGHTTEXTUREFRAME', 'COLOR2', 'SRGBTINT']


def param_slots(M):
    """m_Index address -> param name, over all initializers (CShaderParam: name at +0, index +0x14)."""
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    slots = {}
    fns = list(init_functions(M))
    for ad, _, size in fns:
        regs = {}
        for i in cs.disasm(M.read(ad, size), ad):
            m = re.match(r'(e\w\w), \[ebx ([+-]) (0x[0-9a-f]+)\]$', i.op_str)
            if i.mnemonic == 'lea' and m:
                t = (M.got + int(m.group(3), 16) * (1 if m.group(2) == '+' else -1)) & 0xffffffff
                regs[m.group(1)] = M.describe(t)
                continue
            m = re.match(r'dword ptr \[ebx ([+-]) (0x[0-9a-f]+)\], (e\w\w)$', i.op_str)
            if i.mnemonic == 'mov' and m:
                t = (M.got + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)) & 0xffffffff
                d = regs.get(m.group(3))
                if d and re.match(r"^'\$\w+'$", d):
                    slots[t + 0x14] = d[2:-1]
    return slots


def dump(M, slots, ad, size):
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    ins = list(cs.disasm(M.read(ad, size), ad))
    base = count = None
    regs = {}
    fields = collections.OrderedDict()
    for k, i in enumerate(ins):
        if i.mnemonic == 'mov' and re.match(r'ecx, (0x[0-9a-f]+|\d+)$', i.op_str) and count is None:
            count = int(i.op_str.split(', ')[1], 0)
        if i.mnemonic == 'mov' and re.match(r'cl, (0x[0-9a-f]+|\d+)$', i.op_str) and count is None:
            count = int(i.op_str.split(', ')[1], 0)
        m = re.match(r'e\w\w, \[ebp - (0x[0-9a-f]+)\]$', i.op_str)
        if i.mnemonic == 'lea' and m and base is None:
            base = int(m.group(1), 16)
        m = re.match(r'(e\w\w), dword ptr \[ebx ([+-]) (0x[0-9a-f]+)\]$', i.op_str)
        if i.mnemonic == 'mov' and m:
            t = (M.got + int(m.group(3), 16) * (1 if m.group(2) == '+' else -1)) & 0xffffffff
            regs[m.group(1)] = slots.get(t, f'@{t:#x}')
            continue
        m = re.match(r'dword ptr \[ebp - (0x[0-9a-f]+)\], (\w+)$', i.op_str)
        if i.mnemonic == 'mov' and m and base is not None:
            off = base - int(m.group(1), 16)
            if 0 <= off < (count or 0x400) * 4:
                v = m.group(2)
                if v.startswith('e'):
                    val = regs.get(v, '?' + v)
                else:
                    n = int(v, 0)
                    val = STD[n] if 0 <= n < len(STD) else str(n)
                fields.setdefault(off, val)
            continue
        m = re.match(r'(e\w\w), ', i.op_str)
        if m and i.mnemonic not in ('cmp', 'test'):
            regs.pop(m.group(1), None)
    return count, fields


def dump_global(M, slots, ad, size):
    """Vars_t held in a static object: stores to GOT-relative addresses, base = lowest address."""
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    regs, stores = {}, collections.OrderedDict()
    for i in cs.disasm(M.read(ad, size), ad):
        m = re.match(r'(e\w\w), dword ptr \[ebx ([+-]) (0x[0-9a-f]+)\]$', i.op_str)
        if i.mnemonic == 'mov' and m:
            t = (M.got + int(m.group(3), 16) * (1 if m.group(2) == '+' else -1)) & 0xffffffff
            regs[m.group(1)] = slots.get(t, f'@{t:#x}')
            continue
        m = re.match(r'dword ptr \[ebx ([+-]) (0x[0-9a-f]+)\], (\w+)$', i.op_str)
        if i.mnemonic == 'mov' and m:
            t = (M.got + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)) & 0xffffffff
            v = m.group(3)
            if v.startswith('e'):
                val = regs.get(v, '?' + v)
            else:
                n = int(v, 0)
                val = STD[n] if 0 <= n < len(STD) else str(n)
            stores.setdefault(t, val)
            continue
        m = re.match(r'(e\w\w), ', i.op_str)
        if m and i.mnemonic not in ('cmp', 'test'):
            regs.pop(m.group(1), None)
    named = {a: v for a, v in stores.items() if not v.startswith(('?', '@'))}
    base = min(named) if named else None
    return base, collections.OrderedDict((a - base, v) for a, v in stores.items() if a >= base)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('pat')
    ap.add_argument('--global', dest='glob', action='store_true', help='Vars_t is a static object')
    a = ap.parse_args()
    M = Mod(LIB[a.m])
    slots = param_slots(M)
    rx = re.compile(a.pat)
    dm = demangle(list(M.names.values()))
    for ad, n in sorted(M.names.items()):
        if rx.search(n) or rx.search(dm.get(n, '')):
            if a.glob:
                count, fields = dump_global(M, slots, ad, M.sizes[ad])
                count = f'at {count:#x}' if count else None
            else:
                count, fields = dump(M, slots, ad, M.sizes[ad])
            print(f"== {dm.get(n, n)} struct {count} ints")
            for off, v in fields.items():
                print(f"  {off:#05x} [{off // 4:3}] {v}")


if __name__ == '__main__':
    main()
