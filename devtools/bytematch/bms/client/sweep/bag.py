#!/usr/bin/env python3
"""Layout-independent comparison of one function: instruction multisets, ours vs retail.

usage: bag.py <obj.o> <symbol-regex> [--regs]
Registers, stack offsets and branch targets are normalized (unless --regs keeps registers), so
block order, register choice and spill slots drop out; what is left are operations one side has
more of (+ retail, - ours), e.g. a missing reload, an extra constant or a different call.
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fdiff import Obj, retail_image, retail_lines  # noqa: E402

REG = re.compile(r'\b(e[abcd]x|e[sd]i|[abcd][lh]|[sd]il?|xmm\d)\b')


def norm(key, regs):
    key = re.sub(r'\[ebp - 0x[0-9a-f]+\]', '[S]', key)
    key = re.sub(r'\[esp \+ 0x[0-9a-f]+\]', '[A]', key)
    key = re.sub(r'(\.bss|_ZZ\w+|_ZGV\w+)(\+0x[0-9a-f]+)?', 'STATIC', key)
    key = re.sub(r'\[(\.rodata\+)?0x[0-9a-f]+\]', '[ADDR]', key)
    key = re.sub(r'\[\.LC\d+\]', '[ADDR]', key)
    key = re.sub(r'([CD])[12]E', r'\1xE', key)
    key = re.sub(r' - 0x2eee30\]', ' + K]', key)
    if not regs:
        key = REG.sub(lambda m: 'X' if m.group(1).startswith('xmm') else 'R', key)
    if key.startswith(('nop', 'lea esi, [esi', 'lea edi, [edi', 'xchg ax, ax')):
        return None
    return key


def main():
    regs = '--regs' in sys.argv
    args = [a for a in sys.argv[1:] if a != '--regs']
    o = Obj(args[0])
    rx = re.compile(args[1])
    name, shndx, start, size = next(f for f in o.funcs if rx.search(f[0]))
    im = retail_image()
    addr, rsize = im.names[name]
    ours = collections.Counter(filter(None, (norm(k, regs) for _, _, k in o.lines(shndx, start, size))))
    ret = collections.Counter(filter(None, (norm(k, regs) for _, _, k in retail_lines(im, addr, rsize))))
    print(f'== {name} ours={size} retail={rsize}; instructions {sum(ours.values())} vs {sum(ret.values())}')
    for k in sorted(set(ours) | set(ret), key=lambda k: (ret[k] - ours[k], k)):
        d = ret[k] - ours[k]
        if d:
            print(f'{d:+4d}  {k}')


if __name__ == '__main__':
    main()
