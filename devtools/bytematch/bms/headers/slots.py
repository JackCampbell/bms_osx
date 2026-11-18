#!/usr/bin/env python3
"""Print a class's vtable side by side: retail (reference.json.gz) and our tree (clang probe).

usage: slots.py --tree DIR --context CTX CLASS [FROM [TO]]

Uses the layouts lane's probe (devtools/bytematch/bms/layouts/srclayouts.py), so the source
side is exactly what check_layouts.py compares. Rows where both sides are named and differ
are marked with '!'.
"""
import argparse
import gzip
import json
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'layouts'))
import diff  # noqa: E402
import srclayouts  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', required=True)
    ap.add_argument('--context', required=True)
    ap.add_argument('cls')
    ap.add_argument('lo', nargs='?', type=int, default=0)
    ap.add_argument('hi', nargs='?', type=int, default=10 ** 6)
    a = ap.parse_args()
    ref = json.load(gzip.open(os.path.join(HERE, '..', 'layouts', 'reference.json.gz')))
    strings = ref['strings']
    rc = ref['contexts'][a.context][a.cls]
    rtabs = {off: [strings[i] if i >= 0 else None for i in sl] for off, sl in rc['t']}
    decls, includers = srclayouts.scan_decls(a.tree)
    with tempfile.TemporaryDirectory() as wd:
        probes, fails, _ = srclayouts.probe_context(a.tree, a.context, {a.cls}, decls, includers, wd, 1)
    if a.cls not in probes:
        print('probe failed:', fails.get(a.cls))
        return 1
    stabs = {t['offset_to_top']: [diff.source_sig(x, None) for x in t['slots']] for t in probes[a.cls]['tables']}
    for off in sorted(set(rtabs) | set(stabs), reverse=True):
        r, s = rtabs.get(off, []), stabs.get(off, [])
        print(f'table offset_to_top {off}: retail {len(r)} ours {len(s)}')
        for i in range(max(len(r), len(s))):
            if not a.lo <= i <= a.hi:
                continue
            x = r[i] if i < len(r) else '-'
            y = s[i] if i < len(s) else '-'
            y = None if y == 'pure' else y
            bad = '!' if x and y and x != '-' and y != '-' and not diff.same_sig(x, y) else ' '
            print(f'{bad}{i:4d}  {x or "?":60.60s}  {y or "?"}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
