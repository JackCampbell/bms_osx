#!/usr/bin/env python3
"""Summarise every static initializer of a retail render module (from .init_array): ConVars
constructed (name, default), combo tables registered, shader params, in code order.

usage: initscan.py -m <dbg|dx9|...> [--json out]
"""
import sys, os, re, json, struct, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdis import Mod, LIB
from combos import Image, find_semantics, BIN
import capstone


def scan(M, sems, ad, size):
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    events, strs = [], []
    for i in cs.disasm(M.read(ad, size), ad):
        m = re.search(r'\[ebx ([+-]) (0x[0-9a-f]+)\]', i.op_str)
        if m and i.mnemonic != 'call':
            t = (M.got + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)) & 0xffffffff
            if t in sems:
                events.append(('combo', sems[t]['shader']))
            d = M.describe(t)
            if d and d.startswith("'"):
                strs.append(d.strip("'"))
        if i.mnemonic == 'call' and i.op_str.startswith('0x'):
            n = M.names.get(int(i.op_str, 16)) or M.plt.get(int(i.op_str, 16) & ~15) or ''
            if 'ConVarC' in n:
                events.append(('convar', strs[-2:]))
            elif 'InsertBefore' in n or 'Grow' in n:
                p = [s for s in strs if s.startswith('$')]
                if p:
                    events.append(('param', p[-1]))
            strs = []
    return events


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('--json')
    a = ap.parse_args()
    M = Mod(LIB[a.m])
    img = Image(f'{BIN}/{LIB[a.m]}.so')
    sems = find_semantics(img)
    ia = M.elf.get_section_by_name('.init_array')
    ptrs = []
    # .init_array holds R_386_RELATIVE pointers; values are stored in place
    for off in range(0, ia['sh_size'], 4):
        ptrs.append(struct.unpack('<I', ia.data()[off:off + 4])[0])
    starts = sorted(set(M.names) | set(ptrs))
    out = []
    for p in ptrs:
        nxt = next((s for s in starts if s > p), p + 4096)
        size = M.sizes.get(p) or (nxt - p)
        ev = scan(M, sems, p, size)
        out.append(dict(addr=p, name=M.names.get(p), events=ev))
        cv = [e[1] for e in ev if e[0] == 'convar']
        co = [e[1] for e in ev if e[0] == 'combo']
        pa = [e[1] for e in ev if e[0] == 'param']
        print(f"{p:#x} {M.names.get(p) or '?'}: {len(cv)} convars {len(co)} combos {len(pa)} params"
              f" | {[c[-1] if c else '' for c in cv]} | {co[:4]}")
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
