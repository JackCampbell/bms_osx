#!/usr/bin/env python3
"""Per-function status of one TU: fnmatch_named JSON vs the retail TU from the server manifest.

usage: fnlist.py <tu.json> [--all]
Lists retail functions of the TU (manifest order) with our status, then our functions that
are not in that TU. Without --all, exact functions are summarized instead of listed.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MANIFEST = os.path.join(HERE, '..', 'manifest-server', 'server.manifest.json')


def main():
    rows = json.load(open(sys.argv[1]))
    show_all = '--all' in sys.argv
    tu = os.path.basename(sys.argv[1])[:-5] + '.cpp'
    d = json.load(open(MANIFEST))
    ff = d['function_fields']
    t = next(t for t in d['tus'] if t['basename'] == tu or t['file'].endswith('/' + tu))
    ours = {r['name']: r for r in rows}
    n_ex = b_ex = n = b = 0
    for f in t['functions']:
        f = dict(zip(ff, f))
        if f['kind'] == 'startup':
            continue
        r = ours.pop(f['name'], None)
        st = r['status'] if r else 'MISSING'
        n += 1; b += f['size']
        if st == 'exact':
            n_ex += 1; b_ex += f['size']
            if not show_all:
                continue
        extra = f" ours={r['size']} {r['cls'] or ''}" if r and st != 'exact' else ''
        print(f"  {st:10} {f['size']:6} {f['phase']:4} {f['dem']}{extra}")
    for r in ours.values():
        if r['status'] != 'exact':
            print(f"  {'other-' + r['status']:10} {r['size']:6}      {r['name']}")
    print(f"  TU {tu}: exact {n_ex}/{n} functions, {b_ex}/{b} bytes")


if __name__ == '__main__':
    main()
