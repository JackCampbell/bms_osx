#!/usr/bin/env python3
"""Side-by-side disassembly, ours vs retail by symbol name, for every matching symbol.

usage: fdiff.py [--retail SO] [--ctx N] [--full] [--max N] <obj.o|dir> <symbol regex (mangled or demangled)>

Default prints only differing regions (with N lines of context, default 3); relocated
operands are not masked, so compare shapes. Retail call targets are annotated.
"""
import sys, os, re, argparse, difflib, subprocess
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
sys.path.insert(0, HERE)
from fnmatch_named import load_retail, obj_functions, retail_bytes, iter_objs
from rdis import RETAIL
import capstone

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def dis(code):
    out = []
    for i in cs.disasm(code, 0):
        op = i.op_str
        if i.mnemonic in ('call', 'jmp') or i.mnemonic.startswith('j'):
            op = re.sub(r'0x[0-9a-f]+', 'X', op) if i.mnemonic == 'call' else op
        out.append(f"{i.mnemonic} {op}")
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--retail', default=RETAIL)
    ap.add_argument('--ctx', type=int, default=3)
    ap.add_argument('--full', action='store_true')
    ap.add_argument('--max', type=int, default=20)
    ap.add_argument('objs')
    ap.add_argument('pat')
    a = ap.parse_args()
    R = load_retail(a.retail)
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
            rb = retail_bytes(R, addr, size)
            x, y = dis(fn['code']), dis(rb)
            print(f"== {dm.get(fn['name'])} ours={fn['size']} retail={size} @{addr:#x}")
            if a.full:
                for p, q in __import__('itertools').zip_longest(x, y, fillvalue=''):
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
