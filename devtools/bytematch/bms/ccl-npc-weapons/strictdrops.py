#!/usr/bin/env python3
"""Lane functions that are masked-exact but fail the matcher's strict checks (fnmatch_named's target
and literal checks), with what differs.

usage: strictdrops.py [--set brief|weapons|hud|all] [--objdir DIR]
"""
import argparse, collections, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tumatch as tm  # noqa: E402
fm = tm.fm


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--set', default='all')
    ap.add_argument('--objdir', default=os.path.join(tm.TREE, 'game', 'client', 'obj_ccl'))
    a = ap.parse_args()
    R = fm.load_retail(tm.RETAIL, [tm.MAP], targets=True)
    bysize = collections.defaultdict(list)
    for fn in sorted(os.listdir(a.objdir)):
        if fn.endswith('.o'):
            for f in fm.obj_functions(os.path.join(a.objdir, fn), refs=True):
                f['obj'] = fn
                bysize[f['size']].append(f)
    man = {t['link_index']: t for t in json.load(open(tm.MANIFEST))['tus']}
    for link, path in tm.lane_tus(a.set):
        for addr_s, size, *_ in man[link]['functions']:
            addr = int(addr_s, 16)
            if addr in tm.EXCLUDE:
                continue
            rb = fm.retail_bytes(R, addr, size)
            cands = [f for f in bysize.get(size, []) if fm.masked_eq(rb, f['code'], f['mask'])]
            if not cands or any(fm.strict_exact(R, f, addr, rb) for f in cands):
                continue
            f = cands[0]
            bad, _ = fm.target_misses(R, f, addr, rb)
            lit = fm.literal_misses(R, f, rb)
            print(f"{link:4} {addr_s} {size:5} {f['obj']}: {f['name']}")
            for b in bad:
                print(f'       target: {b}')
            for l in lit or []:
                print(f'       literal: {l}')


if __name__ == '__main__':
    main()
