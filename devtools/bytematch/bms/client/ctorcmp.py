#!/usr/bin/env python3
"""Find member offset shifts between a retail client.so function and ours.

usage: ctorcmp.py <retail addr|name> <obj.o> <symbol> [--all]

Both functions are disassembled; every access [this + disp] (this = the register loaded from
[ebp + 8] and its copies) becomes a token (mnemonic, access size, immediate). The two token
streams are aligned (difflib) and each aligned run prints our offset, the retail offset and the
shift, so inserted or removed members show up as steps in the shift. Constructors and
destructors work best (long runs of member initialization). --all prints every aligned access,
otherwise only shift changes and unaligned stretches.
"""
import argparse, difflib, os, sys
import capstone
from capstone import x86
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from client_tus import Retail, DEPOT
from fnmatch_client import obj_functions
from rdis import load

_cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_cs.detail = True


def accesses(code, addr=0):
    this, out = set(), []
    for ins in _cs.disasm(code, addr):
        ops = ins.operands
        if ins.mnemonic == 'mov' and len(ops) == 2 and ops[0].type == x86.X86_OP_REG:
            src = ops[1]
            if src.type == x86.X86_OP_MEM and src.mem.base == x86.X86_REG_EBP and src.mem.disp == 8:
                this.add(ops[0].reg)
                continue
            if src.type == x86.X86_OP_REG and src.reg in this:
                this.add(ops[0].reg)
                continue
            this.discard(ops[0].reg)
        for op in ops:
            if op.type == x86.X86_OP_MEM and op.mem.base in this and op.mem.index == 0:
                imm = next((o.imm for o in ops if o.type == x86.X86_OP_IMM), None)
                out.append(((ins.mnemonic, op.size, imm), op.mem.disp, ins.address))
                break
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('retail')
    ap.add_argument('obj')
    ap.add_argument('symbol')
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    fns, byname = load()
    ra = int(a.retail, 16) if a.retail.startswith('0x') else byname[a.retail]
    r = Retail(DEPOT)
    rcode = r.code(ra, int(fns[ra]['size']))
    ours = next(f for f in obj_functions(a.obj) if f['name'] == a.symbol)
    R, O = accesses(rcode, ra), accesses(ours['code'])
    sm = difflib.SequenceMatcher(None, [t for t, _, _ in O], [t for t, _, _ in R], autojunk=False)
    print(f'retail {len(R)} accesses, ours {len(O)}, ratio {sm.ratio():.2f}')
    last = None
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            for k in range(i2 - i1):
                (t, od, _), (_, rd, raddr) = O[i1 + k], R[j1 + k]
                sh = rd - od
                if a.all or sh != last:
                    print(f'  ours {od:6d} retail {rd:6d} shift {sh:+5d}  {t[0]} {t[1]}  @{raddr:#x}')
                last = sh
        else:
            od = sorted({d for _, d, _ in O[i1:i2]})
            rd = sorted({d for _, d, _ in R[j1:j2]})
            print(f'  {tag:7s} ours {od[:12]}{"..." if len(od) > 12 else ""} retail {rd[:12]}'
                  f'{"..." if len(rd) > 12 else ""}')


if __name__ == '__main__':
    main()
