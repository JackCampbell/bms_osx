#!/usr/bin/env python3
"""Rank the TUs of a render module by retail bytes that are not byte-exact yet.

usage: rankmiss.py <render.sh/tu.sh result json> <retail .so> [--top N] [--list OBJ]
Every retail function (FDE ranges from .eh_frame) is one of: exact (matched by the json), near
miss (named in ours but different), or missing (no function of ours claims it). Missing functions
are attributed to the TU of their nearest claimed neighbours in address order when both sides
agree, else to '?'. --list prints one TU's missing and near-miss functions with retail addresses.
"""
import sys, json, argparse, bisect, collections
from elftools.elf.elffile import ELFFile

ap = argparse.ArgumentParser()
ap.add_argument('json'); ap.add_argument('so')
ap.add_argument('--top', type=int, default=40); ap.add_argument('--list')
a = ap.parse_args()

fde = {}
for e in ELFFile(open(a.so, 'rb')).get_dwarf_info().EH_CFI_entries():
    h = getattr(e, 'header', None)
    if h is not None and 'initial_location' in h:
        fde[h['initial_location']] = h['address_range']

claim = {}
for r in json.load(open(a.json)):
    if r['retail']:
        claim[int(r['retail'], 16)] = (r['obj'], r['status'], r['name'], r['size'])

addrs = sorted(fde)
owner = [claim[x][0] if x in claim else None for x in addrs]
per = collections.defaultdict(lambda: dict(exact=0, near=0, miss=0, nmiss=0, nnear=0, rows=[]))
for i, x in enumerate(addrs):
    sz = fde[x]
    if x in claim:
        o, st, name, _ = claim[x]
        if st == 'exact':
            per[o]['exact'] += sz
        else:
            per[o]['near'] += sz; per[o]['nnear'] += 1; per[o]['rows'].append((x, sz, 'near', name))
        continue
    p = next((owner[j] for j in range(i - 1, -1, -1) if owner[j]), None)
    n = next((owner[j] for j in range(i + 1, len(addrs)) if owner[j]), None)
    o = p if p == n else '?'
    per[o]['miss'] += sz; per[o]['nmiss'] += 1; per[o]['rows'].append((x, sz, 'miss', f'(between {p} and {n})'))

if a.list:
    for x, sz, k, name in sorted(per[a.list]['rows']):
        print(f'{x:#08x} {sz:6} {k:4} {name[:110]}')
    sys.exit()
rows = sorted(per.items(), key=lambda kv: -(kv[1]['miss'] + kv[1]['near']))
tot = sum(v['exact'] + v['near'] + v['miss'] for v in per.values())
print(f"{'obj':40} {'missing B':>9} {'#':>4} {'near B':>8} {'#':>4} {'exact B':>8}")
for o, v in rows[:a.top]:
    if v['miss'] + v['near'] == 0:
        break
    print(f"{o:40} {v['miss']:9} {v['nmiss']:4} {v['near']:8} {v['nnear']:4} {v['exact']:8}")
print(f"total retail bytes {tot}, exact {sum(v['exact'] for v in per.values())}, "
      f"near {sum(v['near'] for v in per.values())}, missing {sum(v['miss'] for v in per.values())}")
