#!/usr/bin/env python3
"""Recover a struct's member types from a retail implicit copy (member-wise loads/stores).

usage: copyshape.py <demangled function regex> [--src REG] [--retail SO]

Scans the function for loads from [<src> + off] (default: whichever base register is loaded
most often): mov r32 -> 'i' (int/pointer), movss -> 'f', movzx byte -> 'b', movzx word -> 'w',
fld qword/movsd -> 'd'. Loop copies show as indexed loads ('[base + idx + off]') and are reported
as array ranges. Prints offset:type runs.
"""
import sys, re, argparse, collections
sys.path.insert(0, __import__('os').path.dirname(__file__))
from rdis import Img, demangle_all, RETAIL
import capstone
from capstone import x86

KIND = {'mov': 'i', 'movss': 'f', 'movzx': None, 'movsd': 'd', 'fld': None, 'movq': 'q', 'movaps': 'x', 'movups': 'x'}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('pat')
    ap.add_argument('--src')
    ap.add_argument('--retail', default=RETAIL)
    a = ap.parse_args()
    I = Img(a.retail)
    names = [n for _, _, n in I.funcs]
    dm = dict(zip(names, demangle_all(names)))
    rx = re.compile(a.pat)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    for addr, size, name in I.funcs:
        if not size or not rx.search(dm[name]):
            continue
        loads = collections.defaultdict(list)
        idx = collections.defaultdict(set)
        for ins in cs.disasm(I.read(addr, size), addr):
            if ins.mnemonic not in KIND or len(ins.operands) != 2:
                continue
            src = ins.operands[1]
            if src.type != x86.X86_OP_MEM or ins.operands[0].type == x86.X86_OP_MEM:
                continue
            base = ins.reg_name(src.mem.base) if src.mem.base else None
            if base in (None, 'ebp', 'esp', 'ebx'):
                continue
            k = KIND[ins.mnemonic]
            if ins.mnemonic == 'movzx':
                k = 'b' if src.size == 1 else 'w'
            if ins.mnemonic == 'fld':
                k = 'd' if src.size == 8 else 'F'
            if src.mem.index:
                idx[base].add(src.mem.disp)
                continue
            loads[base].append((src.mem.disp, k, src.size))
        if not loads:
            continue
        base = a.src or max(loads, key=lambda b: len(loads[b]))
        print(f"== {dm[name]} (src {base})")
        offs = sorted(set(loads[base]))
        line = []
        for off, k, sz in offs:
            line.append(f"{off:#x}:{k}")
        print('  ' + ' '.join(line))
        if idx.get(base):
            print(f"  indexed (loop) loads with disps {sorted(hex(d) for d in idx[base])}")


if __name__ == '__main__':
    main()
