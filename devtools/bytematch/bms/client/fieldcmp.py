#!/usr/bin/env python3
"""Compare retail client field offsets of a class with a source layout.

usage: fieldcmp.py [--tree sdkmp|leak|ours|<layout.json>] <class> [...]

Retail offsets come from the datatables lane's client.json: the class's RecvTable (via its
ClientClass, or DT_<name minus C_>), nested non-base tables, and the class's datamaps
(prediction maps and datadescs). Source offsets come from the layouts lane's clang layouts
(layouts-scratch/source/<tree>.json). Output is in source field order with the retail offset
and the shift, so inserted members show up as steps in the shift column.
"""
import argparse, json, os

DT = '/Volumes/Storage/sco/bms-survey/datatables-scratch/client.json'
LAY = '/Volumes/Storage/sco/bms-survey/layouts-scratch/source'


def retail_offsets(d, cls):
    rt = {t['name']: t for t in d['recvtables']}
    tables = [c['table'] for c in d['clientclasses'] if c.get('cls') == cls]
    guess = 'DT_' + (cls[2:] if cls.startswith('C_') else cls[1:] if cls.startswith('C') else cls)
    if guess in rt:
        tables.append(guess)
    out = {}

    def walk(name, base, seen):
        t = rt.get(name)
        if not t or name in seen:
            return
        seen.add(name)
        for p in t['props']:
            if p['name'] == 'baseclass':
                continue
            if p['type'] == 'DPT_DataTable' and p.get('table'):
                walk(p['table'], base + p['offset'], seen)
            elif p['offset'] or p['name'] not in ('movetype', 'movecollide'):
                out.setdefault(p['name'].split('[')[0], ('recv', base + p['offset']))
    for t in tables:
        walk(t, 0, set())
    for m in d['datamaps']:
        if m['cls'] == cls:
            for f in m['fields']:
                out.setdefault(f['name'].split('[')[0], ('dmap', f['offset']))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', default='sdkmp')
    ap.add_argument('classes', nargs='+')
    a = ap.parse_args()
    d = json.load(open(DT))
    path = a.tree if a.tree.endswith('.json') else os.path.join(LAY, a.tree + '.json')
    src = json.load(open(path))['client']
    for cls in a.classes:
        r = retail_offsets(d, cls)
        s = src.get(cls)
        if not s:
            print(f'== {cls}: not in {a.tree}')
            continue
        print(f"== {cls}: source size {s['size']}, {len(r)} retail offsets")
        names = set()
        for off, typ, name in s['fields']:
            names.add(name)
            got = r.get(name)
            if got:
                print(f'{off:6d} {got[1]:6d} {got[1] - off:+5d} {got[0]} {name:40} {typ[:50]}')
            else:
                print(f'{off:6d}      -       {name:40} {typ[:50]}')
        extra = sorted((v[1], k, v[0]) for k, v in r.items() if k not in names)
        for off, k, how in extra:
            print(f'     - {off:6d}       {how} {k}  (retail only)')


if __name__ == '__main__':
    main()
