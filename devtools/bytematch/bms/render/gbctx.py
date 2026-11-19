#!/usr/bin/env python3
"""Print retail instructions around every call to a given target (default CBaseShader::UsingGBuffer)
in the listed functions. usage: gbctx.py -m dx9 [--target 0x14f000] [--before N] [--after N] 0xaddr ..."""
import sys, os, re, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdis import Mod, LIB
import capstone

ap = argparse.ArgumentParser()
ap.add_argument('-m', required=True, choices=LIB)
ap.add_argument('--target', default='0x14f000')
ap.add_argument('--before', type=int, default=6)
ap.add_argument('--after', type=int, default=14)
ap.add_argument('addrs', nargs='+')
a = ap.parse_args()
M = Mod(LIB[a.m])
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
for s in a.addrs:
    ad = int(s, 16)
    ins = list(cs.disasm(M.read(ad, M.fde[ad]), ad))
    print(f"== {ad:#x} {M.names.get(ad, '?')[:90]}")
    for k, i in enumerate(ins):
        if i.mnemonic == 'call' and i.op_str == a.target:
            for j in ins[max(0, k - a.before):k + a.after]:
                note = ''
                m = re.search(r'\[ebx ([+-]) (0x[0-9a-f]+)\]', j.op_str)
                if m:
                    note = M.describe((M.got + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)) & 0xffffffff) or ''
                if j.mnemonic == 'call' and j.op_str.startswith('0x'):
                    t = int(j.op_str, 16)
                    note = M.names.get(t) or M.plt.get(t & ~15) or ''
                print(f"  {j.address:#08x} {j.mnemonic:6} {j.op_str:36} {note[:60]}")
            print('  --')
