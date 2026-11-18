#!/usr/bin/env python3
"""Summarize trivial retail functions (stubs) by demangled-name regex.

usage: stubs.py <regex> [--retail SO]
Prints one line per function: 'void' (empty), 'ret N' (eax constant), 'ret 0.0'/'ret 1.0'
(x87 fldz/fld1), 'ret *this+X' (member load) or 'complex (size)'.
"""
import sys, re, argparse
sys.path.insert(0, __import__('os').path.dirname(__file__))
from rdis import Img, demangle_all, RETAIL
import capstone

SKIP = {'push', 'pop', 'ret', 'nop', 'leave'}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('pat')
    ap.add_argument('--retail', default=RETAIL)
    a = ap.parse_args()
    I = Img(a.retail)
    names = [n for _, _, n in I.funcs]
    dm = dict(zip(names, demangle_all(names)))
    rx = re.compile(a.pat)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for addr, size, name in sorted(I.funcs, key=lambda f: dm[f[2]]):
        if not size or not rx.search(dm[name]):
            continue
        body = [(i.mnemonic, i.op_str) for i in cs.disasm(I.read(addr, size), addr)
                if i.mnemonic not in SKIP and not (i.mnemonic == 'mov' and i.op_str == 'ebp, esp')
                and not i.op_str.startswith('esi, [esi')]
        if not body:
            k = 'void'
        elif body == [('xor', 'eax, eax')]:
            k = 'ret 0'
        elif len(body) == 1 and body[0][0] == 'mov' and body[0][1].startswith('eax, 0x') or \
                len(body) == 1 and re.match(r'eax, \d+$', body[0][1] or '') and body[0][0] == 'mov':
            k = 'ret ' + body[0][1].split(', ')[1]
        elif body == [('fldz', '')]:
            k = 'ret 0.0f'
        elif body == [('fld1', '')]:
            k = 'ret 1.0f'
        elif len(body) == 2 and body[0] == ('mov', 'eax, dword ptr [ebp + 8]') and body[1][0] in ('mov', 'movzx'):
            k = 'ret this' + re.sub(r'.*\[eax( \+ )?', '+', body[1][1]).rstrip(']')
        else:
            k = f'complex ({size})'
        print(f'{k:24} {dm[name]}')


if __name__ == '__main__':
    main()
