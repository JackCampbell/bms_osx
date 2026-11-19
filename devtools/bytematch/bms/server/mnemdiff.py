#!/usr/bin/env python3
"""Align a function's instructions with retail by mnemonic and print only the differing runs.

Operands are normalised (immediates and displacements -> N) so relocated addresses don't count;
a run of `replace` with equal lengths usually means register allocation, `insert`/`delete` means
missing or extra code. Offsets are function-relative.

usage: mnemdiff.py <retail.so> <obj.o> <symbol-regex> [--ops] [--ctx N]
  --ops   align on mnemonic + operands (registers and member displacements kept; ebx-relative GOT
          operands and values >= 0x1000 normalised)
"""
import difflib, os, re, sys
import capstone
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
cs.syntax = capstone.CS_OPT_SYNTAX_INTEL
NUM = re.compile(r'0x[0-9a-f]+|\b\d+\b')


GOT = re.compile(r'\[ebx(?: [+-] 0x[0-9a-f]+)?\]')
BIG = re.compile(r'0x[0-9a-f]{4,}')


def insns(code, keep_small=False):
    out = []
    for i in cs.disasm(code, 0):
        ops = GOT.sub('[ebx+G]', i.op_str)
        ops = BIG.sub('N', ops) if keep_small else NUM.sub('N', ops)
        if i.mnemonic == 'call' or i.mnemonic.startswith('j'):
            ops = NUM.sub('N', ops)
        out.append((i.address, i.mnemonic, ops))
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    use_ops = '--ops' in sys.argv
    ctx = int(sys.argv[sys.argv.index('--ctx') + 1]) if '--ctx' in sys.argv else 0
    if '--ctx' in sys.argv:
        args.remove(sys.argv[sys.argv.index('--ctx') + 1])
    R = load_retail(args[0])
    pat = re.compile(args[2])
    for fn in obj_functions(args[1]):
        if not pat.search(fn['name']):
            continue
        for addr, size in R['names'].get(fn['name'], []):
            a, b = insns(fn['code'], use_ops), insns(retail_bytes(R, addr, size), use_ops)
            key = (lambda x: (x[1], x[2])) if use_ops else (lambda x: x[1])
            print(f"== {fn['name']} ours={fn['size']} ({len(a)} insns) retail={size} ({len(b)} insns)")
            sm = difflib.SequenceMatcher(a=[key(x) for x in a], b=[key(x) for x in b], autojunk=False)
            for op, i1, i2, j1, j2 in sm.get_opcodes():
                if op == 'equal':
                    continue
                print(f"-- {op} ours {i1}:{i2} retail {j1}:{j2}")
                for k in range(max(0, i1 - ctx), i2):
                    print(f"   o {a[k][0]:5x}  {a[k][1]} {a[k][2]}")
                for k in range(max(0, j1 - ctx), j2):
                    print(f"   r {b[k][0]:5x}  {b[k][1]} {b[k][2]}")


if __name__ == '__main__':
    main()
