#!/usr/bin/env python3
"""Layout-independent comparison of one client function (cb-npc3's bag.py for client.so).

usage: bag.py OBJ.o SYMBOL_REGEX RETAIL_ADDR [SIZE] [--regs]
Registers, stack offsets and branch targets are normalized (unless --regs keeps registers), so
block order, register choice and spill slots drop out; what is left are operations one side has
more of (+ retail, - ours).
"""
import collections, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fd  # noqa: E402

REG = re.compile(r'\b(e[abcd]x|e[sd]i|[abcd][lh]|[sd]il?|xmm\d)\b')


def norm(s, regs):
    s = re.sub(r'\[ebp - 0x[0-9a-f]+\]', '[S]', s)
    s = re.sub(r'\[esp \+ 0x[0-9a-f]+\]', '[A]', s)
    s = re.sub(r'^(j\w+|call) 0x[0-9a-f]+$', r'\1 T', s)
    s = re.sub(r'\[(e\w\w)\]', r'[\1 X]', s) if s.startswith(('mov', 'lea', 'cmp')) and '[e' in s and 'esp' not in s and 'ebp' not in s else s
    if not regs:
        s = REG.sub(lambda m: 'X' if m.group(1).startswith('xmm') else 'R', s)
    if s.startswith(('nop', 'lea esi, [esi', 'lea edi, [edi', 'xchg ax, ax')):
        return None
    return s


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    regs = '--regs' in sys.argv
    obj, sym, addr = args[0], args[1], int(args[2], 16)
    fs = [f for f in fd.obj_functions(obj) if re.search(sym, f['name'])]
    f = fs[0]
    size = int(args[3]) if len(args) > 3 else None
    if size is None:
        man = json.load(open(os.path.join(fd.TREE, 'devtools/bytematch/bms/manifest-client/client.manifest.json')))
        size = next((s for t in man['tus'] for a, s, *_ in t['functions'] if int(a, 16) == addr), f['size'])
    rb = fd.retail_bytes(fd.load_retail(fd.RETAIL), addr, size)
    a = collections.Counter(n for n in (norm(x[2], regs) for x in fd.dis(f['code'], 0, f['mask'])) if n)
    b = collections.Counter(n for n in (norm(x[2], regs) for x in fd.dis(rb, 0)) if n)
    print(f"ours {f['name']} {f['size']} B | retail {addr:#x} {size} B")
    for k in sorted(set(a) | set(b), key=lambda k: (a[k] - b[k], k)):
        if a[k] != b[k]:
            print(f'{b[k] - a[k]:+3d}  {k}')


if __name__ == '__main__':
    main()
