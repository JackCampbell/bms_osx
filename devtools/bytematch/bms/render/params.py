#!/usr/bin/env python3
"""Shader parameter blocks (BEGIN_SHADER_PARAMS) from a retail shader DLL's static initializers.

SHADER_PARAM's static CShaderParam constructor is inlined into _GLOBAL__sub_I_*: it stores
m_pName, m_pHelp, m_Type, m_pDefaultValue and m_nFlags (ShaderParamInfo_t at +0/+4/+8/+0xc/+0x10)
straight into the object. This replays those stores and prints SHADER_PARAM lines per TU, and
with --src diffs them against the SHADER_PARAM names declared in materialsystem/stdshaders.

usage: params.py -m <dx9|dbg> [--src DIR] [--tu NAME]
"""
import sys, os, re, glob, struct, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdis import Mod, LIB
import capstone

TYPES = ['TEXTURE', 'INTEGER', 'COLOR', 'VEC2', 'VEC3', 'VEC4', 'ENVMAP', 'FLOAT', 'BOOL', 'FOURCC',
         'MATRIX', 'MATERIAL', 'STRING', 'MATRIX4X2']


def init_functions(M):
    ia = M.elf.get_section_by_name('.init_array')
    ptrs = [struct.unpack('<I', ia.data()[o:o + 4])[0] for o in range(0, ia['sh_size'], 4)]
    starts = sorted(set(M.names) | set(ptrs))
    ptrs += [a for a, n in sorted(M.names.items())
             if ('static_initialization' in n or n.startswith('_GLOBAL__sub_I_')) and a not in ptrs]
    for p in ptrs:
        nxt = next((s for s in starts if s > p), p + 4096)
        yield p, M.names.get(p), M.sizes.get(p) or (nxt - p)


def replay(M, ad, size):
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    regs, mem, order, slots = {}, {}, [], {}
    for i in cs.disasm(M.read(ad, size), ad):
        m = re.match(r'(e\w\w), \[ebx ([+-]) (0x[0-9a-f]+)\]$', i.op_str)
        if i.mnemonic == 'lea' and m:
            t = (M.got + int(m.group(3), 16) * (1 if m.group(2) == '+' else -1)) & 0xffffffff
            d = M.describe(t)
            regs[m.group(1)] = ('s', d[1:-1].encode().decode('unicode_escape')) if d and d[0] in "'\"" else ('a', t)
            continue
        m = re.match(r'dword ptr \[ebx ([+-]) (0x[0-9a-f]+)\], (\w+)$', i.op_str)
        if i.mnemonic == 'mov' and m:
            t = (M.got + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)) & 0xffffffff
            v = m.group(3)
            val = regs.get(v) if v.startswith('e') else ('i', int(v, 0))
            mem[t] = val
            if val and val[0] == 's' and re.match(r'^\$\w+$', val[1]):
                order.append(t)
            continue
        m = re.match(r'(e\w\w), dword ptr \[ebx ([+-]) (0x[0-9a-f]+)\]$', i.op_str)
        if i.mnemonic == 'mov' and m:
            t = (M.got + int(m.group(3), 16) * (1 if m.group(2) == '+' else -1)) & 0xffffffff
            regs[m.group(1)] = mem.get(t)
            continue
        m = re.match(r'dword ptr \[ebp - (0x[0-9a-f]+|\d+)\], (e\w\w)$', i.op_str)
        if i.mnemonic == 'mov' and m:
            slots[int(m.group(1), 0)] = regs.get(m.group(2))
            continue
        m = re.match(r'(e\w\w), dword ptr \[ebp - (0x[0-9a-f]+|\d+)\]$', i.op_str)
        if i.mnemonic == 'mov' and m:
            regs[m.group(1)] = slots.get(int(m.group(2), 0))
            continue
        m = re.match(r'(e\w\w), ', i.op_str)
        if m and i.mnemonic not in ('cmp', 'test', 'push'):
            regs.pop(m.group(1), None)
        if i.mnemonic == 'call':
            for r in ('eax', 'ecx', 'edx'):
                regs.pop(r, None)
    out = []
    for a in order:
        g = lambda o: mem.get(a + o)
        name, help_, typ, dflt, flags = g(0), g(4), g(8), g(12), g(16)
        out.append(dict(name=name[1][1:], help=help_[1] if help_ and help_[0] == 's' else None,
                        type=TYPES[typ[1]] if typ and typ[0] == 'i' and typ[1] < len(TYPES) else '?',
                        default=dflt[1] if dflt and dflt[0] == 's' else None,
                        flags=flags[1] if flags and flags[0] == 'i' else '?'))
    return out


def fmt(p):
    q = lambda s: '"' + (s or '').replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'
    if p['flags'] in (0, '?'):
        return f"SHADER_PARAM( {p['name']}, SHADER_PARAM_TYPE_{p['type']}, {q(p['default'])}, {q(p['help'])} )"
    fl = 'SHADER_PARAM_NOT_EDITABLE' if p['flags'] == 1 else str(p['flags'])
    return f"SHADER_PARAM_FLAGS( {p['name']}, SHADER_PARAM_TYPE_{p['type']}, {q(p['default'])}, {q(p['help'])}, {fl} )"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('--src')
    ap.add_argument('--tu')
    a = ap.parse_args()
    M = Mod(LIB[a.m])
    src = {}
    if a.src:
        for p in glob.glob(os.path.join(a.src, '*.cpp')):
            names = re.findall(r'^\s*SHADER_PARAM(?:_FLAGS)?\(\s*(\w+)', open(p, errors='replace').read(), re.M)
            if names:
                src[os.path.basename(p)[:-4].lower()] = names
    for ad, name, size in init_functions(M):
        ps = replay(M, ad, size)
        if not ps:
            continue
        tu = (name or '').replace('_GLOBAL__sub_I_', '').replace('.cpp', '')
        if a.tu and a.tu.lower() not in (tu.lower(), f'{ad:#x}'):
            continue
        names = [p['name'] for p in ps]
        match = [k for k, v in src.items() if v == names]
        if a.src and not a.tu:
            if match:
                continue
            best = max(src.items(), key=lambda kv: len(set(kv[1]) & set(names)) - abs(len(kv[1]) - len(names)),
                       default=(None, []))
            print(f"== {ad:#x} {tu or '?'} ({len(names)} params) closest source {best[0]}:")
            print(f"   retail only: {[n for n in names if n not in best[1]]}")
            print(f"   source only: {[n for n in best[1] if n not in names]}")
            continue
        print(f"== {ad:#x} {tu or '?'}")
        for p in ps:
            print('\t\t' + fmt(p))


if __name__ == '__main__':
    main()
