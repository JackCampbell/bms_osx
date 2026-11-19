#!/usr/bin/env python3
"""Name retail member offsets from the datatables lane's datamaps.

usage: fld.py CLASS OFFSET [OFFSET ...]   offsets in hex (0x14e4) or decimal
       fld.py CLASS --all                 every saved field of CLASS and its bases, by offset

Walks CLASS's datamap base chain and descends into embedded fields; prints the
field covering each offset (name, owning class, type, field offset).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
JSON = os.path.join(HERE, '..', 'datatables', 'json', 'server_srv.json')


def load():
    d = json.load(open(JSON))
    by_name, by_addr = {}, {}
    for m in d['datamaps']:
        by_name.setdefault(m['cls'], m)
        by_addr[m['addr']] = m
    return by_name, by_addr


def fields(cls, by_name, by_addr, base=0, prefix='', seen=None):
    seen = seen if seen is not None else set()
    m = by_name.get(cls)
    while m and m['addr'] not in seen:
        seen.add(m['addr'])
        for f in m['fields']:
            if f['flags'] & 8 and not f['size']:   # input/function entries
                continue
            off = base + f['offset']
            ptr = 'FTYPEDESC_PTR' in f.get('flag_names', [])
            size = 4 if ptr else f['size']
            yield off, size, prefix + f['name'], m['cls'], f['type'] + (' *' if ptr else '')
            td = f.get('td')
            sub = by_name.get(td) or by_addr.get(td) if isinstance(td, str) else None
            if f['type'] == 'FIELD_EMBEDDED' and sub and not ptr:
                yield from fields(sub['cls'], by_name, by_addr, off, prefix + f['name'] + '.', set())
        m = by_addr.get(m.get('base_addr')) if m.get('base_addr') else None


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    by_name, by_addr = load()
    cls = sys.argv[1]
    if cls not in by_name:
        sys.exit(f'no datamap for {cls}')
    allf = sorted(set(fields(cls, by_name, by_addr)))
    if sys.argv[2] == '--all':
        for off, size, name, owner, typ in allf:
            print(f'0x{off:04x} {size:4d} {name:40s} {owner:28s} {typ}')
        return
    for a in sys.argv[2:]:
        want = int(a, 0)
        hits = [f for f in allf if f[0] <= want < f[0] + max(f[1], 1)]
        if not hits:
            near = [f for f in allf if abs(f[0] - want) <= 16]
            print(f'0x{want:x}: no field; nearby: ' +
                  ', '.join(f'{n}@0x{o:x}' for o, s, n, c, t in near))
        for off, size, name, owner, typ in hits:
            print(f'0x{want:x}: {name} ({owner}, {typ}, at 0x{off:x}+{want - off})')


if __name__ == '__main__':
    main()
