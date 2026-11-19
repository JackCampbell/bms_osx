#!/usr/bin/env python3
"""Compact unified diff (ours vs retail) of one function's instructions, relocated operands normalized.

usage: fd.py OBJ SYMBOL_REGEX [context]
Calls/jumps print as 'call ?'/'jcc ?', ebx-relative (GOT/GOTOFF) displacements as [ebx+?].
"""
import difflib, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
import capstone  # noqa: E402
from fnmatch_named import load_retail, obj_functions, retail_bytes  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def norm(code):
    out = []
    for i in cs.disasm(code, 0):
        op = i.op_str
        if i.mnemonic.startswith('j') or i.mnemonic == 'call':
            if re.fullmatch(r'0x[0-9a-f]+', op):
                op = '?'
        op = re.sub(r'\[ebx ([+-]) 0x[0-9a-f]+\]', '[ebx+?]', op)
        op = re.sub(r'\[ebx\]', '[ebx+?]', op)
        if i.mnemonic == 'add' and op.startswith('ebx, '):
            op = 'ebx, ?'
        out.append(f'{i.mnemonic} {op}'.strip())
    return out


def main():
    obj, pat = sys.argv[1], re.compile(sys.argv[2])
    ctx = int(sys.argv[3]) if len(sys.argv) > 3 else 2
    R = load_retail(RETAIL)
    for fn in obj_functions(obj):
        if not pat.search(fn['name']):
            continue
        for addr, size in R['names'].get(fn['name'], []):
            a, b = norm(fn['code']), norm(retail_bytes(R, addr, size))
            print(f'== {fn["name"]} ours={fn["size"]} retail={size} @{addr:#x}')
            for l in list(difflib.unified_diff(a, b, 'ours', 'retail', n=ctx, lineterm=''))[2:]:
                print(l)
        break


if __name__ == '__main__':
    main()
