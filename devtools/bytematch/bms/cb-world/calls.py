#!/usr/bin/env python3
"""Ordered direct call targets of one function, ours vs retail, as a unified diff (layout order).

usage: calls.py [--obj DIR] OBJ_BASENAME MANGLED_NAME
"""
import argparse
import difflib
import os
import sys

import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes, norm  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(TREE, 'game', 'server', 'obj_cbw'))
    ap.add_argument('base')
    ap.add_argument('name')
    a = ap.parse_args()
    R = load_retail(RETAIL, targets=True)
    T = R['T']
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for f in obj_functions(os.path.join(a.obj, a.base + '.o'), refs=True):
        if f['name'] != a.name:
            continue
        refs = {k: name for k, w, kind, name, inner in f['refs'] if kind == 'branch'}
        ours = []
        for i in cs.disasm(f['code'], 0):
            if i.mnemonic == 'call':
                ours.append(norm(refs[i.address + 1]) if i.address + 1 in refs else 'call ' + i.op_str)
        for addr, size in R['names'].get(f['name'], []):
            ret = []
            for i in cs.disasm(retail_bytes(R, addr, size), addr):
                if i.mnemonic != 'call':
                    continue
                try:
                    va = int(i.op_str, 16)
                except ValueError:
                    ret.append('call ' + i.op_str)
                    continue
                if va in T['plt']:
                    ret.append(norm(T['plt'][va]))
                else:
                    ret.append(sorted(T['at'].get(va, {hex(va)}))[0])
            print('ours %d B, %d calls; retail %d B, %d calls' % (f['size'], len(ours), size, len(ret)))
            sys.stdout.writelines(l + '\n' for l in difflib.unified_diff(ours, ret, 'ours', 'retail', n=2, lineterm=''))


if __name__ == '__main__':
    main()
