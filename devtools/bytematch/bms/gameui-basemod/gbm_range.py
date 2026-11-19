#!/usr/bin/env python3
"""Retail-byte coverage of the BaseModUI range of GameUI.so (0x1f4e50-0x21ae90), per retail TU, from
fnmatch_named.py result files (same covered-function rule as ui/coverage.py).

usage: gbm_range.py [--missing N] <result.json> [...]
--missing N lists the N largest uncovered retail functions with names from $MAPS/GameUI.lnx.map.
"""
import csv, json, os, sys

MAPS = os.environ.get('MAPS', '/Volumes/Storage/sco/bms-survey/symbols/out/26713286')
TUS = [  # retail TU start addresses (from function order and in-class/COMDAT tails)
    (0x1f4e50, 'BlackMesaBaseFrame'), (0x1f6d90, 'BlackMesaBasePanel'), (0x1fb560, 'DropDownMenu'),
    (0x1fcb50, 'FlyoutMenu'), (0x1ff500, 'GenericConfirmation'), (0x200490, 'GenericPanelList'),
    (0x204d80, 'HybridButton'), (0x207440, 'LoadSaveGame'), (0x20bda0, 'MainMenu'),
    (0x20c4e0, 'NewGame'), (0x20f220, 'Options'), (0x21ae90, None)]

args = sys.argv[1:]
missing = 0
if args[:1] == ['--missing']:
    missing, args = int(args[1]), args[2:]
funcs = {}
for r in csv.DictReader(open(os.path.join(MAPS, 'GameUI.lnx.csv'))):
    if r['third_party'] == '1' or not r['size']:
        continue
    a = int(r['address'], 16)
    if TUS[0][0] <= a < TUS[-1][0]:
        funcs[a] = int(r['size'])
covered = set()
for p in args:
    for r in json.load(open(p)):
        at = None
        if r['status'] == 'exact':
            at = int(r['retail'], 16)
        elif r.get('found_at') and len(r['found_at']) == 1:
            at = int(r['found_at'][0], 16)
        if at in funcs and (funcs[at] == r['size'] or (funcs[at] > r['size'] and funcs[at] - r['size'] < 16)):
            covered.add(at)
tot_f = tot_b = cov_f = cov_b = 0
for (lo, name), (hi, _) in zip(TUS, TUS[1:]):
    fs = [a for a in funcs if lo <= a < hi]
    cf = [a for a in fs if a in covered]
    b, cb = sum(funcs[a] for a in fs), sum(funcs[a] for a in cf)
    tot_f += len(fs); tot_b += b; cov_f += len(cf); cov_b += cb
    print(f'{name:22s} 0x{lo:x}-0x{hi:x} {len(cf):4d}/{len(fs):<4d} fn  {cb:6d}/{b:<6d} B {100.0 * cb / max(b, 1):5.1f}%')
print(f'{"BaseModUI range":22s} {"":17s} {cov_f:4d}/{tot_f:<4d} fn  {cov_b:6d}/{tot_b:<6d} B {100.0 * cov_b / max(tot_b, 1):5.1f}%')
if missing:
    names = {}
    for l in open(os.path.join(MAPS, 'GameUI.lnx.map')):
        if l.startswith('#'):
            continue
        f = l.rstrip('\n').split('\t')
        names[int(f[0], 16)] = f[1]
    tu = lambda a: [n for (lo, n), (hi, _) in zip(TUS, TUS[1:]) if lo <= a < hi][0]
    for a in sorted((a for a in funcs if a not in covered), key=lambda a: -funcs[a])[:missing]:
        print(f'  0x{a:x} {funcs[a]:5d} {tu(a):20s} {names.get(a, "?")}')
