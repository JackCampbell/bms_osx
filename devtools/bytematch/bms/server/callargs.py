#!/usr/bin/env python3
"""Compare a function call by call: constant stack arguments stored before each call, ours vs retail.

Meant for table/datadesc initialisers (ServerClassInit<DT_*>, datamap builders) where a linear diff
loses alignment after the first extra or missing prop. Call targets are relocations and not compared;
calls are aligned with difflib on their argument tuples.

usage: callargs.py <retail.so> <obj.o> <symbol-regex> [--all]
"""
import difflib, os, re, sys
import capstone
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
ARG = re.compile(r'^mov (?:dword|word|byte) ptr \[esp(?: \+ (0x[0-9a-f]+|\d+))?\], (0x[0-9a-f]+|\d+)$')
FLD = re.compile(r'^(?:fld|fstp|movss)')


def calls(code):
    out, cur = [], {}
    for i in cs.disasm(code, 0):
        s = f"{i.mnemonic} {i.op_str}"
        m = ARG.match(s)
        if m:
            cur[int(m.group(1) or '0', 0)] = int(m.group(2), 0)
        elif i.mnemonic == 'call':
            out.append(tuple(sorted(cur.items())))
            cur = {}
    return out


def fmt(c):
    return ' '.join(f"{o:#x}={v:#x}" for o, v in c)


def main():
    R = load_retail(sys.argv[1])
    pat = re.compile(sys.argv[3])
    show_all = '--all' in sys.argv
    for fn in obj_functions(sys.argv[2]):
        if not pat.search(fn['name']):
            continue
        for addr, size in R['names'].get(fn['name'], []):
            a, b = calls(fn['code']), calls(retail_bytes(R, addr, size))
            print(f"== {fn['name']} ours={fn['size']} retail={size} calls {len(a)}/{len(b)}")
            sm = difflib.SequenceMatcher(a=a, b=b, autojunk=False)
            for op, i1, i2, j1, j2 in sm.get_opcodes():
                if op == 'equal':
                    if show_all:
                        for k in range(i1, i2):
                            print(f"   {k:3d} {fmt(a[k])}")
                    continue
                for k in range(i1, i2):
                    print(f" - {k:3d} {fmt(a[k])}")
                for k in range(j1, j2):
                    print(f" + {k:3d} {fmt(b[k])}")


if __name__ == '__main__':
    main()
