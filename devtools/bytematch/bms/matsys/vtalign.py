#!/usr/bin/env python3
"""Align a class's retail vtable slots against a source tree's slots (owner-free signatures).

usage: vtalign.py <Class> [--tree leak|ours|sdkmp|<path to source json>] [--module materialsystem]
                  [--retail materialsystem_srv] [--all]

Inputs are the layouts lane's data (/Volumes/Storage/sco/bms-survey/layouts-scratch):
retail/<module>.json (vtables from _srv symbols) and source/<tree>.json (clang layouts).
Prints '=' for aligned slots (only with --all), '+' retail-only, '-' source-only, '~' replaced.
"""
import sys, json, re, difflib, argparse, os

D = '/Volumes/Storage/sco/bms-survey/layouts-scratch'


def strip_owner(s):
    # "A<B::C>::D::f(int) const" -> "f(int) const"; destructors -> "~"
    depth, cut = 0, 0
    paren = s.find('(')
    head = s if paren < 0 else s[:paren]
    for i, c in enumerate(head):
        if c == '<':
            depth += 1
        elif c == '>':
            depth -= 1
        elif c == ':' and depth == 0 and i + 1 < len(head) and head[i + 1] == ':':
            cut = i + 2
    r = s[cut:]
    return '~' if r.startswith('~') else r


_cache = {}


def load(p):
    if p not in _cache:
        _cache[p] = json.load(open(p))
    return _cache[p]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cls')
    ap.add_argument('--tree', default='leak')
    ap.add_argument('--module', default='materialsystem')
    ap.add_argument('--retail', default='materialsystem_srv')
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    R = load(f'{D}/retail/{a.retail}.json')['classes']
    sp = a.tree if os.path.exists(a.tree) else f'{D}/source/{a.tree}.json'
    S = load(sp)[a.module]
    rc, sc = R.get(a.cls), S.get(a.cls)
    if not rc:
        sys.exit(f'{a.cls}: not in retail {a.retail}')
    if not sc:
        sys.exit(f'{a.cls}: not in source {a.tree}/{a.module}')
    print(f"{a.cls}: retail size {rc.get('size')} source size {sc.get('size')}")
    st = {t['offset_to_top']: t for t in sc['tables']}
    for rt in rc['tables']:
        off = rt['offset_to_top']
        r = rt['slots']
        s = st.get(off, {}).get('slots', [])
        rn, sn = [strip_owner(x) for x in r], [strip_owner(x) for x in s]
        print(f"-- table offset_to_top={off}: retail {len(r)} slots, source {len(s)}")
        sm = difflib.SequenceMatcher(None, sn, rn, autojunk=False)
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == 'equal':
                if a.all:
                    for k in range(j2 - j1):
                        print(f"  = [{j1 + k:3}] {r[j1 + k]}")
                continue
            for k in range(i1, i2):
                print(f"  - src[{k:3}] {s[k]}")
            for k in range(j1, j2):
                print(f"  + [{k:3}] {r[k]}")


if __name__ == '__main__':
    main()
