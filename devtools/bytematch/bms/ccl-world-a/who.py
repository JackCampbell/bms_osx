#!/usr/bin/env python3
"""Name retail client.so functions by finding a byte-identical compiled function in object dirs.

usage: who.py <0xaddr> [...] [--objs DIR ...]

For each address, takes the retail function's size from the client map/manifest (or the lane TUs)
and prints every compiled function of that size in the object dirs that equals it under
relocation masking. Default object dirs: bms-client-r2's full client build and bms-ccl-shared's.
"""
import argparse, collections, glob, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import lane  # noqa: E402
fm = lane.fm

DEFAULT_OBJS = [
    '/Users/yashsingh/.t3/worktrees/source-engine/t3-d30b64f1-24ed7222c403e400/game/client/obj_r12_client_bms',
    '/Users/yashsingh/.t3/worktrees/source-engine/t3-dedf6c65-5ab520cd1c717a75/game/client/obj_ccls',
]


def sizes():
    out = {}
    d = json.load(open(lane.MANIFEST))
    for t in d['tus']:
        for f in t['functions']:
            out[int(f[0], 16)] = f[1]
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='+')
    ap.add_argument('--objs', nargs='*', default=DEFAULT_OBJS)
    a = ap.parse_args()
    R = fm.load_retail(lane.RETAIL)
    sz = sizes()
    want = {int(x, 16): sz.get(int(x, 16)) for x in a.addrs}
    need = {s for s in want.values() if s}
    bysize = collections.defaultdict(list)
    for d in a.objs:
        for o in glob.glob(os.path.join(d, '*.o')):
            try:
                fns = fm.obj_functions(o)
            except Exception:
                continue
            for fn in fns:
                if fn['size'] in need:
                    bysize[fn['size']].append((os.path.basename(o), fn))
    for ad, s in want.items():
        if not s:
            print(f'{ad:#x}: size unknown')
            continue
        rb = fm.retail_bytes(R, ad, s)
        hits = sorted({f'{o}:{fn["name"]}' for o, fn in bysize.get(s, ()) if fm.masked_eq(rb, fn['code'], fn['mask'])})
        print(f'{ad:#x} ({s}): ' + (', '.join(hits[:4]) if hits else '-'))


if __name__ == '__main__':
    main()
