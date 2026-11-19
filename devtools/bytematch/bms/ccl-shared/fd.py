#!/usr/bin/env python3
"""Side-by-side disassembly of one of our functions and a retail client.so function.

usage: fd.py OBJ.o SYMBOL_REGEX RETAIL_ADDR [--all]
OBJ.o may be a basename in game/client/obj_ccls. Lines that differ (ignoring relocated
immediates/displacements) are marked with '*'; --all prints matching lines too.
"""
import difflib, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'client'))
from fnmatch_client import load_retail, obj_functions, retail_bytes  # noqa: E402
import capstone

TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
RETAIL = os.environ.get('RETAIL', '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so')
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def norm(ins):
    s = f'{ins.mnemonic} {ins.op_str}'
    if ins.mnemonic == 'call' and not s.startswith('call dword'):
        return 'call X'
    if s.startswith('add ebx,') or s.startswith('add ecx,'):
        return s[:8] + ' X'
    s = re.sub(r'\[(e\w\w) [-+] 0x[0-9a-f]+\]', r'[\1 X]', s) if 'ebx' in s or 'ecx' in s else s
    s = re.sub(r'\[(ebx|ecx)\]', r'[\1 X]', s)
    s = re.sub(r'0x[0-9a-f]{5,}', 'X', s)
    return s


def dis(code, base, mask=None):
    out = []
    for i in cs.disasm(code, base):
        m = ''
        if mask is not None:
            r = i.address - base
            if any(mask[k] == 0 for k in range(r, r + i.size)):
                m = ' R'
        out.append((i.address - base, f'{i.mnemonic} {i.op_str}{m}', norm(i)))
    return out


def main():
    obj, sym, addr = sys.argv[1], sys.argv[2], int(sys.argv[3], 16)
    if not os.path.exists(obj):
        obj = os.path.join(TREE, 'game/client/obj_ccls', obj if obj.endswith('.o') else obj + '.o')
    fs = [f for f in obj_functions(obj) if re.search(sym, f['name'])]
    if not fs:
        sys.exit('no symbol')
    f = fs[0]
    R = load_retail(RETAIL)
    import subprocess
    size = int(sys.argv[4]) if len(sys.argv) > 4 and sys.argv[4].isdigit() else None
    if size is None:
        from tumatch import names  # noqa
        import json
        man = json.load(open(os.path.join(TREE, 'devtools/bytematch/bms/manifest-client/client.manifest.json')))
        for t in man['tus']:
            for a, s, *_ in t['functions']:
                if int(a, 16) == addr:
                    size = s
        if size is None:
            size = f['size']
    rb = retail_bytes(R, addr, size)
    a = dis(f['code'], 0, f['mask'])
    b = dis(rb, 0)
    print(f"ours {f['name']} {f['size']} B | retail {addr:#x} {size} B")
    sm = difflib.SequenceMatcher(a=[x[2] for x in a], b=[x[2] for x in b], autojunk=False)
    show_all = '--all' in sys.argv
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == 'equal':
            if show_all:
                for k in range(i2 - i1):
                    print(f"  {a[i1+k][0]:4x} {a[i1+k][1]:44.44} | {b[j1+k][0]:4x} {b[j1+k][1]}")
            else:
                print(f'  ... {i2 - i1} same')
            continue
        n = max(i2 - i1, j2 - j1)
        for k in range(n):
            l = a[i1 + k] if i1 + k < i2 else None
            r = b[j1 + k] if j1 + k < j2 else None
            ls = f'{l[0]:4x} {l[1]:44.44}' if l else ' ' * 49
            rs = f'{r[0]:4x} {r[1]}' if r else ''
            print(f'* {ls} | {rs}')


if __name__ == '__main__':
    main()
