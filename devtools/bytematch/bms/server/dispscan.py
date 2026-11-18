#!/usr/bin/env python3
"""List retail functions that use memory displacements in a range (member-offset hunting).

usage: dispscan.py [--so PATH] [--name REGEX] LO HI
Prints function, instruction and displacement for every memory operand with
LO <= disp < HI whose base is not esp/ebp/ebx (stack and GOT accesses are skipped).
"""
import argparse
import re

import capstone

from rdis import SO, Image


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--so', default=SO)
    ap.add_argument('--name', default='.')
    ap.add_argument('lo', type=lambda s: int(s, 0))
    ap.add_argument('hi', type=lambda s: int(s, 0))
    a = ap.parse_args()
    im = Image(a.so)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    skip = {capstone.x86.X86_REG_ESP, capstone.x86.X86_REG_EBP, capstone.x86.X86_REG_EBX}
    rx = re.compile(a.name)
    for name, addr, size in sorted(im.funcs, key=lambda f: f[1]):
        if not rx.search(name):
            continue
        code = im.bytes_at(addr, size)
        if code is None:
            continue
        for ins in cs.disasm(code, addr):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM and op.mem.base not in skip and a.lo <= op.mem.disp < a.hi:
                    print(f'{name} {ins.address:#x} {ins.mnemonic} {ins.op_str}')


if __name__ == '__main__':
    main()
