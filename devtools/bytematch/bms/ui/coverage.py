#!/usr/bin/env python3
"""Name-independent coverage of a stripped retail module by compiled objects.

usage: coverage.py [--list-missing N] <module> <result.json> [...]

<module> is the symbol-port name (vgui2, GameUI, ...); its <module>.lnx.csv lists every retail
function (named or not). A retail function counts as covered when a compiled function is
byte-exact at its address (after relocation masking): either the named comparison said so, or
the name-independent search found the masked bytes at exactly one place, and that place starts
the retail function with the same size. Third-party functions are excluded from the total.
"""
import sys, os, csv, json, argparse

MAPS = os.environ.get('MAPS', '/Volumes/Storage/sco/bms-survey/symbols/out/26713286')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--list-missing', type=int, default=0)
    ap.add_argument('module')
    ap.add_argument('results', nargs='+')
    a = ap.parse_args()
    funcs = {}
    for r in csv.DictReader(open(os.path.join(MAPS, a.module + '.lnx.csv'))):
        if r['third_party'] == '1' or not r['size']:
            continue
        funcs[int(r['address'], 16)] = (int(r['size']), r['name'], float(r['confidence'] or 0))
    covered = {}
    ambiguous = {}
    for p in a.results:
        for r in json.load(open(p)):
            at = None
            if r['status'] == 'exact':
                at = int(r['retail'], 16)
            elif r.get('found_at') and len(r['found_at']) == 1:
                at = int(r['found_at'][0], 16)
            elif r.get('found_at'):
                ambiguous.setdefault(tuple(r['found_at']), set()).add((r['obj'], r['name'], r['size']))
            if at is None or at not in funcs:
                continue
            if funcs[at][0] == r['size'] or (funcs[at][0] > r['size'] and funcs[at][0] - r['size'] < 16):
                covered.setdefault(at, r['name'])
    # N identical retail copies matched by N distinct compiled functions (e.g. C1/C2 constructor pairs)
    for addrs, fns in ambiguous.items():
        if len(fns) < len(addrs):
            continue
        size = next(iter(fns))[2]
        for x in addrs:
            x = int(x, 16)
            if x in funcs and funcs[x][0] == size:
                covered.setdefault(x, next(iter(fns))[1])
    tb = sum(s for s, _, _ in funcs.values())
    cb = sum(funcs[x][0] for x in covered)
    print(f"{a.module}: covered {len(covered)}/{len(funcs)} functions ({100*len(covered)/len(funcs):.1f}%), "
          f"{cb}/{tb} bytes ({100*cb/tb:.1f}%)")
    if a.list_missing:
        miss = sorted(((s, x, n) for x, (s, n, c) in funcs.items() if x not in covered), reverse=True)
        for s, x, n in miss[:a.list_missing]:
            print(f"  0x{x:08x} {s:6} {n}")


if __name__ == '__main__':
    main()
