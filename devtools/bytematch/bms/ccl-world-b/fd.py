#!/usr/bin/env python3
"""Side-by-side disassembly of one compiled function against a retail client.so address.

usage: fd.py <obj.o> <symbol-regex> <retail addr> [max lines]
Lines whose masked bytes differ are marked '!'. Relocated fields are shown as in the object
(zero) and as in retail (resolved), so call/data operands differ by design: compare the marks.
"""
import os
import re
import sys

import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'client'))
from fnmatch_client import load_retail, obj_functions, retail_bytes  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def main():
    obj, pat, addr = sys.argv[1], re.compile(sys.argv[2]), int(sys.argv[3], 16)
    lim = int(sys.argv[4]) if len(sys.argv) > 4 else 200
    R = load_retail(RETAIL)
    fns = [f for f in obj_functions(obj) if pat.search(f['name'])]
    if not fns:
        sys.exit('no symbol matches')
    f = fns[0]
    size = max(f['size'], 1)
    rb = retail_bytes(R, addr, size + 64)
    ours = list(cs.disasm(f['code'], 0))
    theirs = list(cs.disasm(rb, 0))
    print(f"{f['name']} ours {f['size']} bytes, retail {addr:#x}")
    n = 0
    for i in range(max(len(ours), len(theirs))):
        a = ours[i] if i < len(ours) else None
        b = theirs[i] if i < len(theirs) else None
        if a is None and (b is None or b.address >= f['size']):
            break
        sa = f"{a.address:4x} {a.mnemonic} {a.op_str}" if a else ''
        sb = f"{b.mnemonic} {b.op_str}" if b else ''
        diff = True
        if a and b and a.size == b.size and a.address == b.address:
            diff = any(f['code'][k] != rb[k] and f['mask'][k] for k in range(a.address, a.address + a.size))
        print(f"{'!' if diff else ' '} {sa:<48} | {sb}")
        n += 1
        if n >= lim:
            break


if __name__ == '__main__':
    main()
