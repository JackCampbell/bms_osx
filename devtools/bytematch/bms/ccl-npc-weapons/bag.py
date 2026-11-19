#!/usr/bin/env python3
"""Layout-independent comparison of one function against retail client.so (cb-npc3's bag.py
for the stripped client): instruction multisets with registers, stack offsets, branch targets
and relocated operands normalized, so block order, register choice and spill slots drop out.
What's left are operations one side has more of (+ retail, - ours).

usage: bag.py OBJ.o SYMBOL_REGEX RETAIL_ADDR [SIZE] [--regs]
"""
import collections, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fd  # noqa: E402

REG = re.compile(r'\b(e[abcd]x|e[sd]i|[abcd][lh]|[sd]il?|xmm\d)\b')


def key(s, regs):
    s = s.replace(' R', '')
    if re.match(r'(call|j\w+) (0x[0-9a-f]+|\d+)$', s):
        return s.split(' ')[0] + ' L'
    s = re.sub(r'\[ebx( [-+] 0x[0-9a-f]+)?\]', '[G]', s)
    s = re.sub(r'^(add ebx), .*', r'\1, G', s)
    s = re.sub(r'0x[0-9a-f]{5,}', 'X', s)
    s = re.sub(r'\[ebp - 0x[0-9a-f]+\]', '[S]', s)
    s = re.sub(r'\[esp \+ 0x[0-9a-f]+\]', '[A]', s)
    s = re.sub(r'\[esp\]', '[A]', s)
    if not regs:
        s = REG.sub(lambda m: 'X' if m.group(1).startswith('xmm') else 'R', s)
    if s.startswith(('nop', 'lea R, [R]', 'lea R, [R + eiz]', 'xchg ax, ax')):
        return None
    return s


def main():
    regs = '--regs' in sys.argv
    args = [a for a in sys.argv[1:] if a != '--regs']
    obj, sym, addr = args[0], args[1], int(args[2], 16)
    if not os.path.exists(obj):
        obj = os.path.join(fd.TREE, 'game/client/obj_ccl', obj if obj.endswith('.o') else obj + '.o')
    f = next(f for f in fd.obj_functions(obj) if re.search(sym, f['name']))
    size = int(args[3]) if len(args) > 3 else f['size']
    rb = fd.retail_bytes(fd.load_retail(fd.RETAIL), addr, size)
    ours = collections.Counter(k for k in (key(x[1], regs) for x in fd.dis(f['code'], 0, f['mask'])) if k)
    theirs = collections.Counter(k for k in (key(x[1], regs) for x in fd.dis(rb, 0)) if k)
    print(f"ours {f['name']} {f['size']} B, {sum(ours.values())} ops | retail {addr:#x} {size} B, {sum(theirs.values())} ops")
    rows = [(theirs[k] - ours[k], k) for k in set(ours) | set(theirs) if theirs[k] != ours[k]]
    for d, k in sorted(rows, key=lambda r: (-abs(r[0]), r[1])):
        print(f'{d:+4d}  {k}')


if __name__ == '__main__':
    main()
