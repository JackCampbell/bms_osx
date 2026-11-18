#!/usr/bin/env python3
"""First masked byte difference of a symbol: firstdiff.py <obj.o> <mangled symbol> [retail]"""
import sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes
import capstone
R = load_retail(sys.argv[3] if len(sys.argv) > 3 else '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/materialsystem_srv.so')
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
for fn in obj_functions(sys.argv[1]):
    if fn['name'] != sys.argv[2]:
        continue
    addr, size = R['names'][fn['name']][0]
    rb = retail_bytes(R, addr, size)
    for k in range(min(size, fn['size'])):
        if fn['mask'][k] and rb[k] != fn['code'][k]:
            print(f"first diff at +{k:#x}: ours {fn['code'][k]:#04x} retail {rb[k]:#04x}")
            for i in cs.disasm(fn['code'][max(0, k - 12):k + 12], max(0, k - 12)):
                print('  ours  ', hex(i.address), i.mnemonic, i.op_str)
            for i in cs.disasm(rb[max(0, k - 12):k + 12], max(0, k - 12)):
                print('  retail', hex(i.address), i.mnemonic, i.op_str)
            break
    else:
        print('no masked diff in common prefix; sizes', fn['size'], size)
    break
