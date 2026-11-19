#!/usr/bin/env python3
"""Why a lane function fails the strict metric: every call/data target and literal that differs from retail.

usage: strictwhy.py [--obj DIR] OBJ_BASENAME FUNCTION_SUBSTRING [...]
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes, target_misses, literal_misses  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(TREE, 'game', 'server', 'obj_cbw'))
    ap.add_argument('base')
    ap.add_argument('funcs', nargs='+')
    a = ap.parse_args()
    R = load_retail(RETAIL, targets=True)
    for f in obj_functions(os.path.join(a.obj, a.base + '.o'), refs=True):
        if not any(s in f['name'] for s in a.funcs):
            continue
        cands = R['names'].get(f['name'], [])
        for addr, size in cands:
            rb = retail_bytes(R, addr, size)
            bad, _ = target_misses(R, f, addr, rb)
            lit = literal_misses(R, f, rb)
            print(f"{f['name']} @ {addr:#x}: {len(bad)} target, {len(lit)} literal")
            for b in bad:
                print('   T', b)
            for l in lit:
                print('   L', l)


if __name__ == '__main__':
    main()
