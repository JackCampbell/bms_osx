#!/usr/bin/env python3
"""Layout-independent comparison of one function, ours vs retail (render version of cb-npc3's bag.py).

usage: bag.py -m <togl|shaderapidx9|dbg|dx9> [--regs] [--min N] <obj.o|dir> <symbol regex>
Instructions are normalized (registers unless --regs, stack slots, GOT offsets, branch targets,
padding nops dropped) and counted per side; prints operations one side has more of
(+ retail has more, - ours has more), so block order and register choice drop out.
"""
import argparse, collections, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from fdiff import LIB, BIN, mapfile, dis, load_retail, obj_functions, retail_bytes, iter_objs

REG = re.compile(r'\b(e[abcd]x|e[sd]i|[abcd][lh]|[abcd]x|[sd]il?|xmm\d)\b')


def norm(key, regs):
    if key.startswith(('nop', 'lea esi, [esi', 'lea edi, [edi', 'xchg ax, ax')):
        return None
    key = re.sub(r'\[ebp - 0x[0-9a-f]+\]', '[S]', key)
    key = re.sub(r'\[esp \+ 0x[0-9a-f]+\]', '[A]', key)
    key = re.sub(r'\[esp\]', '[A]', key)
    if not regs:
        key = REG.sub(lambda m: 'X' if m.group(1).startswith('xmm') else 'R', key)
    return key


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('--regs', action='store_true')
    ap.add_argument('--min', type=int, default=1)
    ap.add_argument('obj')
    ap.add_argument('pat')
    a = ap.parse_args()
    lib = LIB[a.m]
    R = load_retail(f'{BIN}/{lib}.so', [mapfile(lib)])
    rx = re.compile(a.pat)
    fn = next(f for o in iter_objs([a.obj]) for f in obj_functions(o) if rx.search(f['name']))
    addr, size = R['names'][fn['name']][0]
    ours = collections.Counter(k for k in (norm(x, a.regs) for x in dis(fn['code'], True)) if k)
    ret = collections.Counter(k for k in (norm(x, a.regs) for x in dis(retail_bytes(R, addr, size), True)) if k)
    print(f"== {fn['name']} ours={fn['size']} retail={size}  insns {sum(ours.values())} / {sum(ret.values())}")
    rows = [(ret[k] - ours[k], k) for k in set(ours) | set(ret) if abs(ret[k] - ours[k]) >= a.min]
    for d, k in sorted(rows, key=lambda r: (-abs(r[0]), r[1])):
        print(f"  {d:+4d}  {k}")


if __name__ == '__main__':
    main()
