#!/usr/bin/env python3
"""Side-by-side disassembly of one function: compiled object vs retail (by symbol name).

usage: fndiff.py <retail.so> <obj.o> <symbol-regex> [max_lines]
"""
import sys, re, itertools
import capstone
from fnmatch_named import load_retail, obj_functions, retail_bytes

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def dis(code):
    return [f"{i.mnemonic} {i.op_str}" for i in cs.disasm(code, 0)]


def main():
    R = load_retail(sys.argv[1])
    pat = re.compile(sys.argv[3])
    lim = int(sys.argv[4]) if len(sys.argv) > 4 else 80
    for fn in obj_functions(sys.argv[2]):
        if not pat.search(fn['name']):
            continue
        for addr, size in R['names'].get(fn['name'], []):
            rb = retail_bytes(R, addr, size)
            a, b = dis(fn['code']), dis(rb)
            print(f"== {fn['name']} ours={fn['size']} retail={size} @{addr:#x}")
            for x, y in itertools.islice(itertools.zip_longest(a, b, fillvalue=''), lim):
                print(f"{'  ' if x == y else '* '}{x:48.48} | {y}")
        break


if __name__ == '__main__':
    main()
