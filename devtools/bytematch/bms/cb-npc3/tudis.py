#!/usr/bin/env python3
"""Annotated retail disassembly of every function of one TU (manifest order).

usage: tudis.py [--cls CLASS[,CLASS2]] <tu-basename> [name-regex] > out.s
--cls: annotate `call [reg + off]` with that class's retail vtable slot names (first match).
Calls/jumps show target symbols, %ebx-relative operands show GOT symbols, strings or
.rodata constant values (float for 4-byte, double for 8-byte operands).
"""
import json
import os
import re
import sys

import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from fdiff import retail_image, const_str, mem_size, MEMRX  # noqa: E402

MANIFEST = os.path.join(HERE, '..', 'manifest-server', 'server.manifest.json')


VT = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/server_srv.json'


def main():
    args = sys.argv[1:]
    slots = []
    if args and args[0] == '--cls':
        R = json.load(open(VT))['classes']
        for c in args[1].split(','):
            slots.append((c, R[c]['tables'][0]['slots']))
        args = args[2:]
    tu = args[0]
    rx = re.compile(args[1]) if len(args) > 1 else None
    d = json.load(open(MANIFEST))
    ff = d['function_fields']
    t = next(t for t in d['tus'] if t['file'].endswith('/' + tu) or t['basename'] == tu)
    im = retail_image()
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    for f in t['functions']:
        f = dict(zip(ff, f))
        if rx and not rx.search(f['dem'] or f['name']):
            continue
        addr, size = f['srv'], f['size']
        print(f"\n== {f['dem']}  [{f['name']}] @{addr:#x} size {size} {f['phase']}")
        cx_pic = False
        for ins in cs.disasm(im.bytes_at(addr, size), addr):
            note = ''
            if ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_JUMP):
                op = ins.operands[0] if ins.operands else None
                if op is not None and op.type == capstone.x86.X86_OP_IMM and not (addr <= op.imm < addr + size):
                    note = im.name_at(op.imm) or ''
                    cx_pic = cx_pic or note == '__x86.get_pc_thunk.cx'
                elif op is not None and op.type == capstone.x86.X86_OP_MEM and op.mem.index == 0 \
                        and op.mem.base != capstone.x86.X86_REG_EBP and op.mem.disp % 4 == 0 and slots:
                    i = op.mem.disp // 4
                    note = ' | '.join(f'{sl[i]}' for c, sl in slots if i < len(sl))
            else:
                txt = f'{ins.mnemonic} {ins.op_str}'
                if cx_pic and not ins.op_str.startswith('ecx, 0x'):
                    txt = txt.replace('[ecx', '[ebx')
                m = MEMRX.search(txt)
                if m and not ins.op_str.startswith('ebx, 0x'):
                    disp = int(m.group(2) or '0', 0) * (1 if m.group(1) != '-' else -1)
                    tgt = (im.got + disp) & 0xffffffff
                    note = im.gotent.get(tgt) or im.name_at(tgt) or ''
                    if note.startswith('.rodata') and ins.mnemonic != 'lea':
                        note = const_str(im.bytes_at(tgt, mem_size(ins)), mem_size(ins)) or note
            print(f'  {ins.address - addr:5x}  {ins.mnemonic:7} {ins.op_str:44} {("; " + note) if note else ""}')


if __name__ == '__main__':
    main()
