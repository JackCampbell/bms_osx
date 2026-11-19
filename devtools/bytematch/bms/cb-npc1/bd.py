#!/usr/bin/env python3
"""Instruction-level diff with encodings (ours vs retail), for length-only differences fd.py hides.

usage: bd.py OBJ MANGLED_NAME
"""
import difflib, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
import capstone  # noqa: E402
from fnmatch_named import load_retail, obj_functions, retail_bytes  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def lines(code, base):
    out = []
    for i in cs.disasm(code, base):
        op = i.op_str
        if i.mnemonic.startswith(('call', 'j')) or 'ebx' in op and ('[ebx' in op) or 'gs:' in op:
            op = '?'
        out.append(f'{i.address - base:4x} {i.bytes.hex():<16} {i.mnemonic} {op} /{i.size}')
    return out


def main():
    obj, name = sys.argv[1], sys.argv[2]
    R = load_retail(RETAIL)
    o = next(f for f in obj_functions(obj) if f['name'] == name)
    addr, size = R['names'][name][0]
    r = retail_bytes(R, addr, size)
    a = lines(bytes(o['code']), 0)
    b = lines(bytes(r), 0)
    strip = lambda l: [x.split(None, 2)[2] for x in l]
    sm = difflib.SequenceMatcher(None, strip(a), strip(b), autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            continue
        for x in a[i1:i2]:
            print('-', x)
        for x in b[j1:j2]:
            print('+', x)
        print('--')


if __name__ == '__main__':
    main()
