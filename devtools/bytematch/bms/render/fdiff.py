#!/usr/bin/env python3
"""Side-by-side disassembly, ours vs retail, for the stripped render modules (names from the
symbol survey's map; matsys/fdiff.py does the same for the symbol-rich materialsystem_srv.so).

usage: fdiff.py -m <togl|shaderapidx9|dbg|dx9|materialsystem> [--ctx N] [--full] [--max N]
                <obj.o|dir> <symbol regex (mangled or demangled)>
Prints only differing regions unless --full; relocated operands are not masked.
"""
import sys, os, re, argparse, difflib, subprocess, itertools
HERE = os.path.dirname(os.path.abspath(__file__))
RB = os.environ.get('RB', '/Volumes/Expansion/mac-ports/blackmesa-work/render/build/devtools/bytematch/bms/linux')
sys.path.insert(0, RB)
from fnmatch_named import load_retail, obj_functions, retail_bytes, iter_objs
import capstone

BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
LIB = dict(togl='libtogl', shaderapidx9='shaderapidx9', dbg='stdshader_dbg', dx9='stdshader_dx9',
           materialsystem='materialsystem')
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def dis(code, mask=False):
    out = []
    for i in cs.disasm(code, 0):
        op = i.op_str
        if i.mnemonic == 'call' and op.startswith('0x'):
            op = 'X'
        if mask:
            op = re.sub(r'\[ebx( [+-] 0x[0-9a-f]+)?\]', '[ebx+G]', op)
            if i.mnemonic.startswith('j') and op.startswith('0x'):
                op = 'X'
            if i.mnemonic == 'add' and op.startswith('ebx, '):
                op = 'ebx, G'
        out.append(f"{i.mnemonic} {op}")
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('--ctx', type=int, default=3)
    ap.add_argument('--full', action='store_true')
    ap.add_argument('--mask', action='store_true', help='mask GOT-relative operands and branch targets')
    ap.add_argument('--max', type=int, default=20)
    ap.add_argument('objs')
    ap.add_argument('pat')
    a = ap.parse_args()
    lib = LIB[a.m]
    R = load_retail(f'{BIN}/{lib}.so', [f'{MAPS}/{lib}.lnx.map'])
    rx = re.compile(a.pat)
    fns = [fn for o in iter_objs([a.objs]) for fn in obj_functions(o)]
    names = [f['name'] for f in fns]
    dm = dict(zip(names, subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True,
                                        text=True).stdout.split('\n')))
    n = 0
    seen = set()
    for fn in fns:
        if fn['name'] in seen or not (rx.search(fn['name']) or rx.search(dm.get(fn['name'], ''))):
            continue
        seen.add(fn['name'])
        for addr, size in R['names'].get(fn['name'], [])[:1]:
            x, y = dis(fn['code'], a.mask), dis(retail_bytes(R, addr, size), a.mask)
            c = R['conf'].get((addr, size))
            print(f"== {dm.get(fn['name'])} ours={fn['size']} retail={size} @{addr:#x} conf={c}")
            if a.full:
                for p, q in itertools.zip_longest(x, y, fillvalue=''):
                    print(f"{'  ' if p == q else '* '}{p:50.50} | {q}")
                continue
            sm = difflib.SequenceMatcher(None, x, y, autojunk=False)
            for grp in sm.get_grouped_opcodes(a.ctx):
                print('  ...')
                for op, i1, i2, j1, j2 in grp:
                    if op == 'equal':
                        for k in range(i2 - i1):
                            print(f"    {x[i1 + k]:50.50} | {y[j1 + k]}")
                    else:
                        for k in range(max(i2 - i1, j2 - j1)):
                            p = x[i1 + k] if i1 + k < i2 else ''
                            q = y[j1 + k] if j1 + k < j2 else ''
                            print(f"  * {p:50.50} | {q}")
            n += 1
        if n >= a.max:
            break


if __name__ == '__main__':
    main()
