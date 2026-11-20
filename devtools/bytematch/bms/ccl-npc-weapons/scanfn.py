#!/usr/bin/env python3
"""scan.py's feature diff (bms-ccl-world-a-r2) for named functions: direct calls, virtual-call offsets and
constant outgoing arguments, ours vs retail client.so.

usage: scanfn.py OBJ SYMREGEX RETAIL_ADDR:SIZE [SYMREGEX RETAIL_ADDR:SIZE ...]
"""
import collections, os, re, sys
import capstone
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'client'))
from fnmatch_client import load_retail, obj_functions, retail_bytes  # noqa: E402

TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
CS = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
CS.syntax = capstone.CS_OPT_SYNTAX_INTEL


def feats(code, base=0):
    c = collections.Counter()
    for ins in CS.disasm(code, base):
        if ins.mnemonic == 'call':
            if 'ptr' in ins.op_str:
                m = re.search(r'\+ (0x[0-9a-f]+|\d+)\]', ins.op_str)
                c['vcall ' + (hex(int(m.group(1), 0)) if m else '0x0')] += 1
            elif re.match(r'e[a-ds][xip]$', ins.op_str):
                c['vcall reg'] += 1
            else:
                c['call'] += 1
        elif ins.mnemonic == 'mov' and re.match(r'(dword|byte) ptr \[esp( \+ (0x[0-9a-f]+|\d+))?\], (0x[0-9a-f]+|\d+)$', ins.op_str):
            c['arg ' + hex(int(ins.op_str.rsplit(', ', 1)[1], 0))] += 1
        elif ins.mnemonic in ('cmp', 'test') and re.search(r', (0x[0-9a-f]+|\d+)$', ins.op_str):
            c['cmp ' + ins.op_str.rsplit(', ', 1)[1]] += 1
    return c


def main():
    obj = sys.argv[1]
    if not os.path.exists(obj):
        obj = os.path.join(TREE, 'game/client/obj_ccl', obj)
    fns = obj_functions(obj)
    R = load_retail(RETAIL)
    args = sys.argv[2:]
    for sym, addr in zip(args[::2], args[1::2]):
        f = next((f for f in fns if re.search(sym, f['name'])), None)
        if not f:
            print(sym, 'not found')
            continue
        a, size = (int(x, 0) for x in addr.split(':'))
        fo, fr = feats(f['code']), feats(retail_bytes(R, a, size), a)
        d = {k: (fo[k], fr[k]) for k in set(fo) | set(fr) if fo[k] != fr[k]}
        print(f"== {f['name']} ours {f['size']} retail {addr}: " + (', '.join(f'{k} {o}/{r}' for k, (o, r) in sorted(d.items())) or 'same'))


if __name__ == '__main__':
    main()
