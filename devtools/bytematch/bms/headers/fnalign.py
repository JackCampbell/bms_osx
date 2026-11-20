#!/usr/bin/env python3
"""Aligned diff of one function, compiled object vs retail (difflib over instructions with
branch targets and relocated operands masked). Prints only differing hunks with context.

usage: fnalign.py <retail.so> <obj.o> <symbol-regex> [context]
"""
import sys, re, difflib, os
import capstone
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def norm(code):
    out = []
    for i in cs.disasm(code, 0):
        op = i.op_str
        if i.mnemonic.startswith('j') or i.mnemonic == 'call':
            op = re.sub(r'0x[0-9a-f]+', 'T', op)
        op = re.sub(r'ebx((?: \+ e[a-z]{2}\*\d)?)(?: [+-] 0x[0-9a-f]+)?\]', r'ebx\1+G]', op)
        if i.mnemonic == 'add' and op.startswith('ebx,'):
            op = 'ebx, G'
        out.append((i.address, f"{i.mnemonic} {op}"))
    return out


def main():
    R = load_retail(sys.argv[1])
    pat = re.compile(sys.argv[3])
    ctx = int(sys.argv[4]) if len(sys.argv) > 4 else 2
    for fn in obj_functions(sys.argv[2]):
        if not pat.search(fn['name']):
            continue
        for addr, size in R['names'].get(fn['name'], []):
            a = norm(fn['code'])
            b = norm(retail_bytes(R, addr, size))
            sa, sb = [x[1] for x in a], [x[1] for x in b]
            sm = difflib.SequenceMatcher(None, sa, sb, autojunk=False)
            print(f"== {fn['name']} ours={fn['size']} ({len(a)} insns) retail={size} ({len(b)} insns) @{addr:#x} ratio={sm.ratio():.4f}")
            for tag, i1, i2, j1, j2 in sm.get_opcodes():
                if tag == 'equal':
                    continue
                print(f"-- {tag} ours +{a[i1][0] if i1 < len(a) else -1:#x} retail {addr + (b[j1][0] if j1 < len(b) else 0):#x}")
                for k in range(max(0, i1 - ctx), i1):
                    print(f"     {sa[k]}")
                for k in range(i1, i2):
                    print(f"   < {sa[k]}")
                for k in range(j1, j2):
                    print(f"   > {sb[k]}")
        break


if __name__ == '__main__':
    main()
