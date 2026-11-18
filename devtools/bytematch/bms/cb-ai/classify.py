#!/usr/bin/env python3
"""Constant returned by each retail `*::Classify()` that is a plain `mov eax, imm` (Class_T evidence)."""
import collections
import sys

import capstone

import os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'linux'))
import fnmatch_named as fm  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
R = fm.load_retail(RETAIL)
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
by = collections.defaultdict(list)
for name, lst in R['names'].items():
    if not name.endswith('8ClassifyEv'):
        continue
    for addr, size in lst:
        ins = list(cs.disasm(fm.retail_bytes(R, addr, size), addr))
        movs = [i for i in ins if i.mnemonic == 'mov' and i.op_str.startswith('eax, 0x') or i.op_str == 'eax, 1']
        if len(ins) <= 8 and len(movs) == 1:
            by[int(movs[0].op_str.split(', ')[1], 0)].append(name)
        elif len(ins) <= 8 and any(i.mnemonic == 'xor' and i.op_str == 'eax, eax' for i in ins):
            by[0].append(name)
for v in sorted(by):
    print(v, ' '.join(sorted(n[3:].split('8Classify')[0].lstrip('0123456789') for n in by[v])))
