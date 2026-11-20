#!/usr/bin/env python3
"""Retail server functions that no object of ours pairs with, attributed to the TU around them.

usage: unpaired.py <result.json> [--min BYTES] [--all]

A retail .text function absent from the result's pairings is credited to an object when the nearest
paired functions on both sides belong to that same object (bms-engine-r3's strdiff.py rule). Own TUs
only (Crowbar files from briefs/crowbar-server-*.txt are skipped) unless --all. Functions whose name
our objects define elsewhere (COMDAT copies kept from another TU) are dropped, so what's left is code
we never compile: missing functions, commands, datadesc/factory instances.
"""
import argparse
import bisect
import glob
import json
import os
import subprocess

from elftools.elf.elffile import ELFFile

R = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('result')
    ap.add_argument('--min', type=int, default=16)
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    crowbar = set()
    for p in glob.glob('/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-*.txt'):
        crowbar |= {os.path.splitext(os.path.basename(l.strip()))[0] + '.o' for l in open(p) if l.strip()}
    res = json.load(open(a.result))
    paired = {int(r['retail'], 16): r['obj'] for r in res if r.get('retail')}
    ournames = {r['name'] for r in res}
    ps = sorted(paired)
    e = ELFFile(open(R, 'rb'))
    text = e.get_section_by_name('.text')
    lo, hi = text['sh_addr'], text['sh_addr'] + text['sh_size']
    funcs = {}
    for s in e.get_section_by_name('.symtab').iter_symbols():
        if s['st_info']['type'] == 'STT_FUNC' and lo <= s['st_value'] < hi and s['st_size'] >= a.min:
            funcs.setdefault(s['st_value'], (s.name, s['st_size']))
    rows = []
    for ad, (n, sz) in sorted(funcs.items()):
        if ad in paired or n in ournames:
            continue
        k = bisect.bisect_right(ps, ad)
        if not (0 < k < len(ps)):
            continue
        ob = paired[ps[k - 1]]
        if ob != paired[ps[k]] or (ob in crowbar and not a.all):
            continue
        rows.append((ob, ad, sz, n))
    dm = subprocess.run(['c++filt'], input='\n'.join(r[3] for r in rows), capture_output=True, text=True).stdout.split('\n')
    tot = {}
    for (ob, ad, sz, n), d in zip(rows, dm):
        tot[ob] = tot.get(ob, 0) + sz
        print(f'{ob:32s} {ad:#09x} {sz:6d} {d[:110]}')
    print('# bytes per object:', ', '.join(f'{o} {b}' for o, b in sorted(tot.items(), key=lambda x: -x[1])))


if __name__ == '__main__':
    main()
