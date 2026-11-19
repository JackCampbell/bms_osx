#!/usr/bin/env python3
"""List direct calls to a retail function, with the containing function and the instructions
that set up the stack arguments just before each call.

usage: [RMAP=<mod>.lnx.map] rcallers.py <retail.so> <target-symbol-or-0xaddr> [context_insns]
"""
import os, sys, bisect, struct, subprocess
import capstone
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'linux'))
from fnmatch_named import load_retail


def main():
    path, tgt = sys.argv[1], sys.argv[2]
    ctx = int(sys.argv[3]) if len(sys.argv) > 3 else 12
    R = load_retail(path, [os.environ['RMAP']] if os.environ.get('RMAP') else [], 0.0)
    if tgt.startswith('0x'):
        t = int(tgt, 16)
    else:
        t = R['names'][tgt][0][0]
    funcs = sorted({(a, s, n) for n, l in R['names'].items() for a, s in l})
    starts = [f[0] for f in funcs]
    text, base = R['text'], R['base']
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    i = text.find(b'\xe8')
    while i != -1:
        if i + 5 <= len(text):
            rel = struct.unpack('<i', text[i + 1:i + 5])[0]
            if base + i + 5 + rel == t:
                at = base + i
                k = bisect.bisect_right(starts, at) - 1
                fa, fs, fn = funcs[k] if k >= 0 else (at, 0, '?')
                if not (fa <= at < fa + fs):
                    fn = '?'
                dm = subprocess.run(['c++filt', fn], capture_output=True, text=True).stdout.strip()
                print(f"== call @{at:#x} in {dm} ({fa:#x})")
                ins = list(cs.disasm(text[fa - base:at - base + 5], fa)) if fn != '?' else []
                for x in ins[-ctx - 1:]:
                    print(f"  {x.address:#x}: {x.mnemonic:6} {x.op_str}")
        i = text.find(b'\xe8', i + 1)


if __name__ == '__main__':
    main()
