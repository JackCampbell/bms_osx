#!/usr/bin/env python3
"""Side-by-side disassembly, ours vs retail, for functions of one object.

usage: fd.py <obj basename or path> <regex on mangled name> [max_lines]
Every function in the object whose mangled name matches (re.search) is shown against the
retail function of the same name; '*' marks differing lines (relocated fields not masked).
"""
import difflib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
import capstone  # noqa: E402
from fnmatch_named import load_retail, obj_functions, retail_bytes, masked_eq  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def dis(code):
    return [f"{i.mnemonic} {i.op_str}" for i in cs.disasm(code, 0)]


def main():
    obj = sys.argv[1]
    if not os.path.exists(obj):
        obj = os.path.join(TREE, 'game', 'server', 'obj_cbw', obj + ('' if obj.endswith('.o') else '.o'))
    pat = re.compile(sys.argv[2])
    lim = int(sys.argv[3]) if len(sys.argv) > 3 else 400
    R = load_retail(RETAIL)
    for fn in obj_functions(obj):
        if not pat.search(fn['name']):
            continue
        for addr, size in R['names'].get(fn['name'], []):
            rb = retail_bytes(R, addr, size)
            ok = size == fn['size'] and masked_eq(rb, fn['code'], fn['mask'])
            print(f"== {fn['name']} ours={fn['size']} retail={size} @{addr:#x} {'EXACT' if ok else ''}")
            if ok:
                continue
            a, b = dis(fn['code']), dis(rb)
            n = 0
            for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
                if op == 'equal':
                    for k in range(i2 - i1):
                        print(f"  {a[i1 + k]:52.52} | {b[j1 + k]}")
                else:
                    for k in range(max(i2 - i1, j2 - j1)):
                        x = a[i1 + k] if i1 + k < i2 else ''
                        y = b[j1 + k] if j1 + k < j2 else ''
                        print(f"* {x:52.52} | {y}")
                n += 1
                if n > lim:
                    break


if __name__ == '__main__':
    main()
