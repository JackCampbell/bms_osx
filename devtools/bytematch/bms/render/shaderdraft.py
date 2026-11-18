#!/usr/bin/env python3
"""Draft a Black Mesa-only shader .cpp from retail stdshader_dx9.so: flags, .inc includes in the
order the static initializer registers them, params, empty-or-not init functions, and the draw
function as an annotated call list (IShaderShadow / IShaderDynamicAPI / IMaterialVar / hardware
config slots named from slots_26713286.tsv) next to the macro sequence from macros.py.

usage: shaderdraft.py <ShaderClass> [--init 0xADDR]   (the initializer is found by combo names)
"""
import sys, os, re, argparse, struct
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from rdis import Mod
from params import init_functions, replay, fmt
from initscan import scan
from combos import Image, find_semantics, BIN
from macros import events
import capstone

SLOTS = {}
for line in open(os.path.join(HERE, 'slots_26713286.tsv')):
    c, i, sig = line.rstrip('\n').split('\t')
    SLOTS.setdefault(c, {})[int(i) * 4] = re.sub(r' \[pure\]', '', sig)


def methods(M, cls):
    key = f'{len(cls)}{cls}7CShader'
    return {n: a for a, n in M.names.items() if key in n}


def annotate(M, ad, size, free=False):
    """free: a helper taking (pShader, params, pShaderAPI, pShaderShadow, ...) instead of a
    CShader method taking (this, params, pShaderShadow, pShaderAPI, ...)."""
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    args = {'0x10': 'IShaderDynamicAPI', '0x14': 'IShaderShadow'} if free else \
        {'0x10': 'IShaderShadow', '0x14': 'IShaderDynamicAPI'}
    who = {}          # register -> interface
    vt = {}           # register holding a vtable -> interface
    out = []
    for i in cs.disasm(M.read(ad, size), ad):
        op = i.op_str
        m = re.match(r'(e\w\w), dword ptr \[ebp \+ (0x10|0x14|0xc)\]$', op)
        if i.mnemonic == 'mov' and m:
            who[m.group(1)] = dict(args, **{'0xc': 'params'})[m.group(2)]
            continue
        m = re.match(r'(e\w\w), dword ptr \[(e\w\w)\]$', op)
        if i.mnemonic == 'mov' and m and who.get(m.group(2)) in ('IShaderShadow', 'IShaderDynamicAPI'):
            vt[m.group(1)] = who[m.group(2)]
            continue
        m = re.match(r'dword ptr \[(e\w\w) \+ (0x[0-9a-f]+|\d+)\]$', op)
        note = ''
        if i.mnemonic == 'call' and m:
            iface = vt.get(m.group(1))
            off = int(m.group(2), 0)
            note = SLOTS.get(iface, {}).get(off, f'{iface or "?"}+{off:#x}')
        elif i.mnemonic == 'call' and op.startswith('0x'):
            t = int(op, 16)
            note = M.names.get(t) or M.plt.get(t & ~15) or op
        elif 'ebx' in op:
            mm = re.search(r'\[ebx ([+-]) (0x[0-9a-f]+)\]', op)
            if mm:
                t = (M.got + int(mm.group(2), 16) * (1 if mm.group(1) == '+' else -1)) & 0xffffffff
                d = M.describe(t)
                if d is None and 0x150000 <= t < 0x170000:
                    d = f'float {struct.unpack("<f", M.read(t, 4))[0]:g}'
                note = d or ''
        if i.mnemonic in ('call',) or note or re.search(r'\], (0x[0-9a-f]+|\d+)$', op) or i.mnemonic.startswith('j') or i.mnemonic in ('cmp', 'test'):
            out.append(f"  {i.address:#08x} {i.mnemonic:6} {op:42} {('; ' + note) if note else ''}")
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cls')
    ap.add_argument('--init')
    a = ap.parse_args()
    M = Mod('stdshader_dx9')
    ms = methods(M, a.cls)
    for n, ad in sorted(ms.items(), key=lambda x: x[1]):
        print(f"// {ad:#x} {M.sizes[ad]:5} {n}")
    flags = next((ad for n, ad in ms.items() if '8GetFlags' in n), None)
    if flags:
        ins = list(capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm(M.read(flags, M.sizes[flags]), flags))
        print('// GetFlags:', '; '.join(f'{i.mnemonic} {i.op_str}' for i in ins if i.mnemonic in ('mov', 'xor') and 'eax' in i.op_str))
    sems = find_semantics(Image(f'{BIN}/stdshader_dx9.so'))
    inits = list(init_functions(M))
    lc = a.cls.lower()
    cand = []
    for ad, n, size in inits:
        if a.init and ad != int(a.init, 16):
            continue
        ev = scan(M, sems, ad, size)
        combos = [e[1] for e in ev if e[0] == 'combo']
        if a.init or any(c.lower().startswith(lc + '_') for c in combos):
            cand.append((ad, ev, size))
    for ad, ev, size in cand[:1]:
        print(f'// initializer {ad:#x}')
        for e in ev:
            if e[0] == 'convar' and e[2] and e[2][0] not in ('r_bloomtintr', 'r_bloomtintg', 'r_bloomtintb', 'r_bloomtintexponent') and 'bloom' not in str(e[2][0]):
                print(f'// ConVar {e[2]}')
        for e in ev:
            if e[0] == 'combo':
                print(f'#include "{e[1]}.inc"')
        print('\tBEGIN_SHADER_PARAMS')
        for p in replay(M, ad, size):
            print('\t\t' + fmt(p))
        print('\tEND_SHADER_PARAMS')
    draw = next((ad for n, ad in ms.items() if 'OnDrawElements' in n), None)
    if draw:
        print('// macros:')
        for entry, at, kind, args in events(M, draw, M.sizes[draw]):
            print(f'//   {kind}( {", ".join(str(x) for x in args)} )')
        print('// draw:')
        print('\n'.join(annotate(M, draw, M.sizes[draw])))


if __name__ == '__main__':
    main()
