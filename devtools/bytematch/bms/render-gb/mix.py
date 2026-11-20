#!/usr/bin/env python3
"""Instruction mix of one function, ours vs retail: per-mnemonic count and byte totals, frame size,
and the operand patterns with the largest byte difference. Points at where a size gap comes from when
the call sequences are equal.

usage: mix.py -m <dx9|dbg|togl|shaderapidx9> <obj.o> <symbol regex> [--top N]
"""
import sys, os, re, argparse, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fdiff import load_retail, obj_functions, retail_bytes, iter_objs, mapfile, LIB, BIN, cs


def mix(code):
    m, b, pat = collections.Counter(), collections.Counter(), collections.Counter()
    frame = None
    for i in cs.disasm(code, 0):
        m[i.mnemonic] += 1
        b[i.mnemonic] += i.size
        op = re.sub(r'0x[0-9a-f]+', 'N', i.op_str)
        pat[f'{i.mnemonic} {op}'] += i.size
        if frame is None and i.mnemonic == 'sub' and i.op_str.startswith('esp, '):
            frame = i.op_str[5:]
    return m, b, pat, frame


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('--top', type=int, default=25)
    ap.add_argument('obj')
    ap.add_argument('pat')
    a = ap.parse_args()
    lib = LIB[a.m]
    R = load_retail(f'{BIN}/{lib}.so', [mapfile(lib)])
    rx = re.compile(a.pat)
    fn = next(f for o in iter_objs([a.obj]) for f in obj_functions(o) if rx.search(f['name']))
    addr, size = R['names'][fn['name']][0]
    om, ob, op, of = mix(fn['code'])
    rm, rb, rp, rf = mix(retail_bytes(R, addr, size))
    print(f"ours {fn['size']} B frame {of}, retail {size} B frame {rf}")
    print(f"{'mnemonic':10} {'ours':>6} {'retail':>6} {'oursB':>7} {'retB':>7} {'dB':>6}")
    for k in sorted(set(om) | set(rm), key=lambda k: -abs(ob[k] - rb[k]))[:a.top]:
        print(f"{k:10} {om[k]:6} {rm[k]:6} {ob[k]:7} {rb[k]:7} {ob[k] - rb[k]:+6}")
    print('\noperand patterns by byte difference (ours - retail):')
    for k in sorted(set(op) | set(rp), key=lambda k: -abs(op[k] - rp[k]))[:a.top]:
        print(f"  {op[k] - rp[k]:+6}  {k}")


if __name__ == '__main__':
    main()
