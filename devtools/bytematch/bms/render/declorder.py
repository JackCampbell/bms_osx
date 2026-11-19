#!/usr/bin/env python3
"""Retail declaration order of a class's own virtuals, recovered from its primary vtable.

Under the Itanium ABI every virtual a class declares that isn't in its primary base gets a slot in
the primary table in declaration order, overriders of secondary-base methods included. Those
secondary-base methods are also reached through this-adjusting thunks in the secondary tables, so a
retail primary slot whose address is a thunk target is named by our secondary-table slot.

usage: declorder.py <clang dump> <class> <module> [--from N]
Prints retail primary slots from N (default: our primary base's slot count is not known here, so
all), each with the secondary-table method it implements (or the map name), next to our slot.
"""
import sys, os, json, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
sys.path.insert(0, HERE)
from fnmatch_named import load_retail, retail_bytes
from vtjoin import clang_tables, BIN, MAPS, LAYOUTS
import capstone

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def thunk_target(R, ad):
    ins = list(cs.disasm(retail_bytes(R, ad, 16) or b'', ad))
    if len(ins) >= 2 and ins[1].mnemonic == 'jmp' and '[esp + 4]' in ins[0].op_str:
        return int(ins[1].op_str, 16)
    return ad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dump')
    ap.add_argument('cls')
    ap.add_argument('module')
    ap.add_argument('--from', dest='start', type=int, default=0)
    a = ap.parse_args()
    R = load_retail(f'{BIN}/{a.module}.so', [f'{MAPS}/{a.module}.lnx.map'])
    byaddr = {}
    for n, vs in R['names'].items():
        for ad, sz in vs:
            byaddr.setdefault(ad, n)
    rc = json.load(open(f'{LAYOUTS}/{a.module}.json'))['classes'][a.cls]
    ours = clang_tables(a.dump, a.cls)
    impl = {}
    for ti in range(1, len(rc['tables'])):
        for k, s in enumerate(rc['tables'][ti]['addrs']):
            t = thunk_target(R, int(s, 16))
            if k < len(ours[ti]):
                impl.setdefault(t, f"T{ti}[{k}] {ours[ti][k]}")
    prim = rc['tables'][0]['addrs']
    for k in range(a.start, max(len(prim), len(ours[0]))):
        ad = int(prim[k], 16) if k < len(prim) else None
        what = impl.get(ad) or (f"map: {byaddr.get(ad, '?')}" if ad else '-')
        mine = ours[0][k] if k < len(ours[0]) else '-'
        print(f"{k:3} {ad and hex(ad)} {what[:90]:90} | ours: {mine[:80]}")


if __name__ == '__main__':
    main()
