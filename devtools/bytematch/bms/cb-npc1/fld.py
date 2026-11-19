#!/usr/bin/env python3
"""Datadesc fields at given offsets along a retail class's base chain.

usage: fld.py CLASS OFFSET [...]      (offsets in hex; prints the nearest field at or below each)
"""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
DT = os.path.join(HERE, '..', 'datatables', 'json', 'server_srv.json')


def main():
    cls, offs = sys.argv[1], [int(o, 16) for o in sys.argv[2:]]
    maps = {}
    for m in json.load(open(DT))['datamaps']:
        maps.setdefault(m['cls'], m)
    fields = []
    c = cls
    while c in maps:
        for f in maps[c]['fields']:
            if isinstance(f, dict) and 'offset' in f:
                fields.append((f['offset'], c, f.get('name') or f.get('fieldName'), f.get('type')))
        c = maps[c]['base']
    fields.sort()
    for o in offs:
        below = [f for f in fields if f[0] <= o]
        f = below[-1] if below else None
        print(f'{o:#x}: ' + (f'{f[1]}::{f[2]} @{f[0]:#x} {f[3]}' if f else '?'))


if __name__ == '__main__':
    main()
