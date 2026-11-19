#!/usr/bin/env python3
"""Print the first instructions where our function's offsets drift from retail's (same instruction
stream, different encodings or padding). usage: offdiv.py <retail.so> <obj.o> <symbol-regex> [N]"""
import os, re, sys
import capstone
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
R = load_retail(sys.argv[1])
pat = re.compile(sys.argv[3])
n = int(sys.argv[4]) if len(sys.argv) > 4 else 6
for fn in obj_functions(sys.argv[2]):
    if not pat.search(fn['name']):
        continue
    for addr, size in R['names'].get(fn['name'], []):
        a = list(cs.disasm(fn['code'], 0)); b = list(cs.disasm(retail_bytes(R, addr, size), 0))
        print(f"== {fn['name']}")
        shown = 0; last = 0
        for x, y in zip(a, b):
            if x.address - y.address != last:
                print(f"  drift {last:+d} -> {x.address - y.address:+d} at ours {x.address:x} ({x.size}B {x.mnemonic} {x.op_str}) retail {y.address:x} ({y.size}B {y.mnemonic} {y.op_str})")
                last = x.address - y.address; shown += 1
                if shown >= n:
                    break
