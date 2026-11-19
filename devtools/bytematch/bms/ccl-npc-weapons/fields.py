#!/usr/bin/env python3
"""Retail client field offsets by name from the datatables lane: RecvTables (following baseclass
chains) and prediction/data maps.

usage: fields.py DT_Name|ClassName [--off 0x954]     (offsets in hex; --off filters one offset)
"""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
J = os.path.join(HERE, '..', 'datatables', 'json', 'client.json')


def main():
    d = json.load(open(J))
    rts = {t['name']: t for t in d['recvtables']}
    want = sys.argv[1]
    off = int(sys.argv[sys.argv.index('--off') + 1], 16) if '--off' in sys.argv else None
    rows = []

    def walk(name, base, depth):
        t = rts.get(name)
        if not t:
            return
        for p in t['props']:
            o = base + p['offset']
            if p['type'] == 'DPT_DataTable':
                if p['name'] == 'baseclass':
                    walk(p.get('table'), base, depth + 1)
                else:
                    rows.append((o, f"{name}.{p['name']} -> {p.get('table')}"))
                    walk(p.get('table'), o, depth + 1)
            else:
                rows.append((o, f"{name}.{p['name']} {p['type']}"))
    if want in rts:
        walk(want, 0, 0)
    dms = {}
    for m in d.get('datamaps', []):
        dms.setdefault(m['cls'], m)
    seen = set()
    c = want
    while c in dms and c not in seen:
        seen.add(c)
        for f in dms[c].get('fields', []):
            rows.append((f.get('offset', 0), f"map:{c}.{f.get('name')} {f.get('type')}"))
        c = dms[c].get('base')
    for o, n in sorted(set(rows)):
        if off is None or o == off:
            print(f'{o:#6x} {n}')


if __name__ == '__main__':
    main()
