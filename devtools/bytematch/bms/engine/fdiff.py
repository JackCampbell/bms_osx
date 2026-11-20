#!/usr/bin/env python3
"""Aligned disassembly diff of one function: compiled object vs retail (by symbol name).

usage: [RMAP=<mod>.lnx.map] [ALL=1] fdiff.py <retail.so> <obj.o> <symbol-regex> [max_lines]
Like linux/fndiff.py, but aligns with difflib (insertions show as one-sided rows) and reads the
symbol lane's name map for stripped modules. Only differing rows and 2 lines of context print
(every row with ALL=1).
"""
import os, sys, re, difflib
import capstone
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def dis(code):
    return [f"{i.mnemonic} {i.op_str}" for i in cs.disasm(code, 0)]


def norm(s):
    return re.sub(r'0x[0-9a-f]+', 'N', s)


def main():
    R = load_retail(sys.argv[1], [os.environ['RMAP']] if os.environ.get('RMAP') else [], 0.0)
    pat = re.compile(sys.argv[3])
    lim = int(sys.argv[4]) if len(sys.argv) > 4 else 200
    for fn in obj_functions(sys.argv[2]):
        if not pat.search(fn['name']):
            continue
        for addr, size in R['names'].get(fn['name'], [])[:1]:
            a, b = dis(fn['code']), dis(retail_bytes(R, addr, size))
            print(f"== {fn['name']} ours={fn['size']} retail={size} @{addr:#x}")
            sm = difflib.SequenceMatcher(None, [norm(x) for x in a], [norm(y) for y in b], autojunk=False)
            out = 0
            for tag, i1, i2, j1, j2 in sm.get_opcodes():
                if tag == 'equal':
                    if os.environ.get('ALL'):
                        for k in range(i1, i2):
                            print(f"  {a[k]:52.52} | {b[j1 + k - i1]}")
                    elif out:
                        for k in range(i1, min(i2, i1 + 2)):
                            print(f"  {a[k]:52.52} | {b[j1 + k - i1]}")
                    continue
                for k in range(max(i2 - i1, j2 - j1)):
                    x = a[i1 + k] if i1 + k < i2 else ''
                    y = b[j1 + k] if j1 + k < j2 else ''
                    print(f"* {x:52.52} | {y}")
                    out += 1
                if out > lim:
                    return


if __name__ == '__main__':
    main()
