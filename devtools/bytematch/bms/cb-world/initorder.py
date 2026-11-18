#!/usr/bin/env python3
"""Call sequence of retail static initializers (_GLOBAL__sub_I_<file>), with string arguments.

usage: initorder.py <file.cpp> [...]
"""
import os
import sys

import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'server'))
import rdis  # noqa: E402


def main():
    im = rdis.Image(rdis.SO)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    for f in sys.argv[1:]:
        name = '_GLOBAL__sub_I_' + os.path.basename(f)
        hit = [x for x in im.funcs if x[0] == name]
        if not hit:
            print(f'{f}: no initializer')
            continue
        _, addr, size = hit[0]
        print(f'== {name}')
        last = ''
        for ins in cs.disasm(im.bytes_at(addr, size), addr):
            if ins.mnemonic == 'lea' and ins.operands[1].type == capstone.x86.X86_OP_MEM and ins.operands[1].mem.base == capstone.x86.X86_REG_EBX:
                n = im.name_at((im.got + ins.operands[1].mem.disp) & 0xffffffff) or ''
                if n.startswith("'"):
                    last = n
            if ins.group(capstone.CS_GRP_CALL):
                op = ins.operands[0]
                if op.type == capstone.x86.X86_OP_IMM:
                    n = im.name_at(op.imm) or hex(op.imm)
                    if 'get_pc_thunk' not in n:
                        print(f'   {n} {last}')
                else:
                    print(f'   <indirect {ins.op_str}> {last}')
                last = ''


if __name__ == '__main__':
    main()
