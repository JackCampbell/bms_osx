#!/usr/bin/env python3
"""Recover the shader-macro sequence of a retail shader function from Crowbar's dump prints.

Every DECLARE_*/SET_* macro prints through ConMsg when g_shaderConfigDumpEnable is set, and the
SET_*_COMBO prints carry the combo name and the source text of the value expression. The print
blocks are moved out of line; they are ordered here by the main-path branch that enters them.

usage: macros.py -m <dx9|dbg> <symbol regex> [--max N]
"""
import sys, os, re, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdis import Mod, LIB, demangle
import capstone

FMT = {
    '\nDECLARE_STATIC_VERTEX_SHADER %s\n': 'DECLARE_STATIC_VERTEX_SHADER',
    '\nDECLARE_STATIC_PIXEL_SHADER %s\n': 'DECLARE_STATIC_PIXEL_SHADER',
    '\nDECLARE_DYNAMIC_VERTEX_SHADER %s\n': 'DECLARE_DYNAMIC_VERTEX_SHADER',
    '\nDECLARE_DYNAMIC_PIXEL_SHADER %s\n': 'DECLARE_DYNAMIC_PIXEL_SHADER',
    'SET_STATIC_VERTEX_SHADER %s\n\n': 'SET_STATIC_VERTEX_SHADER',
    'SET_STATIC_PIXEL_SHADER %s\n\n': 'SET_STATIC_PIXEL_SHADER',
    'SET_DYNAMIC_VERTEX_SHADER %s\n\n': 'SET_DYNAMIC_VERTEX_SHADER',
    'SET_DYNAMIC_PIXEL_SHADER %s\n\n': 'SET_DYNAMIC_PIXEL_SHADER',
    'SET_STATIC_VERTEX_SHADER_COMBO %s = %d (%s)\n': 'SET_STATIC_VERTEX_SHADER_COMBO',
    'SET_STATIC_PIXEL_SHADER_COMBO %s = %d (%s)\n': 'SET_STATIC_PIXEL_SHADER_COMBO',
    'SET_DYNAMIC_VERTEX_SHADER_COMBO %s = %d (%s)\n': 'SET_DYNAMIC_VERTEX_SHADER_COMBO',
    'SET_DYNAMIC_PIXEL_SHADER_COMBO %s = %d (%s)\n': 'SET_DYNAMIC_PIXEL_SHADER_COMBO',
}


def slot(m, g=1):
    off = int(m.group(g + 2), 0) if m.group(g + 2) else 0
    return (m.group(g), -off if m.group(g + 1) == '-' else off)


def events(M, ad, size):
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    ins = list(cs.disasm(M.read(ad, size), ad))
    # string values held in registers / stack slots, tracked linearly (good enough for these blocks)
    regs, slots, out = {}, {}, []
    jumps = {}
    for i in ins:
        if i.mnemonic.startswith('j') and i.op_str.startswith('0x'):
            jumps.setdefault(int(i.op_str, 16), []).append(i.address)
    block = ad
    for k, i in enumerate(ins):
        if k and ins[k - 1].mnemonic in ('jmp', 'ret'):
            block = i.address
        m = re.match(r'(e\w\w), \[ebx ([+-]) (0x[0-9a-f]+)\]', i.op_str)
        if i.mnemonic == 'lea' and m:
            t = (M.got + int(m.group(3), 16) * (1 if m.group(2) == '+' else -1)) & 0xffffffff
            d = M.describe(t)
            regs[m.group(1)] = d[1:-1].encode().decode('unicode_escape') if d and d[0] in "'\"" else None
        m = re.match(r'dword ptr \[(esp|ebp)(?: ([+-]) (0x[0-9a-f]+|\d+))?\], (e\w\w)$', i.op_str)
        if i.mnemonic == 'mov' and m:
            slots[slot(m)] = regs.get(m.group(4))
        m = re.match(r'(e\w\w), dword ptr \[(ebp)(?: ([+-]) (0x[0-9a-f]+|\d+))?\]$', i.op_str)
        if i.mnemonic == 'mov' and m:
            regs[m.group(1)] = slots.get(slot(m, 2))
        if i.mnemonic == 'call' and i.op_str.startswith('0x'):
            name = M.names.get(int(i.op_str, 16)) or M.plt.get(int(i.op_str, 16) & ~15) or ''
            if 'ConMsg' in name:
                fmt = slots.get(('esp', 0))
                kind = FMT.get(fmt)
                if kind:
                    args = [slots.get(('esp', 4))]
                    if kind.endswith('COMBO'):
                        args.append(slots.get(('esp', 12)))
                    entry = min(jumps.get(block, [block]))
                    out.append((entry, i.address, kind, args))
            for r in ('eax', 'ecx', 'edx'):
                regs.pop(r, None)
    out.sort()
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('pat')
    ap.add_argument('--max', type=int, default=1)
    a = ap.parse_args()
    M = Mod(LIB[a.m])
    dm = demangle(list(M.names.values()))
    if a.pat.startswith('0x'):
        hits = [int(a.pat, 16)]
    else:
        rx = re.compile(a.pat)
        hits = sorted(ad for ad, n in M.names.items() if rx.search(n) or rx.search(dm.get(n, '')))[:a.max]
    for ad in hits:
        n = M.names.get(ad, '?')
        print(f"== {ad:#x} {dm.get(n, n)}")
        for entry, at, kind, args in events(M, ad, M.fde.get(ad) or M.sizes[ad]):
            if kind.endswith('COMBO'):
                print(f"  {entry:#x} {kind}( {args[0]}, {args[1]} );")
            else:
                print(f"  {entry:#x} {kind}( {args[0]} );")


if __name__ == '__main__':
    main()
