#!/usr/bin/env python3
"""Why a lane function is masked-exact but not strictly exact: the call/data targets and literals that
fnmatch_named's checks reject, for every 'strict' row tumatch.py reports.

usage: strictwhy.py [--objdir DIR] [--tu LINK ...]
"""
import argparse, collections, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tumatch as T  # noqa: E402
from fnmatch_named import load_retail, obj_functions, retail_bytes, masked_eq, target_misses, literal_misses  # noqa: E402
from tus import lane_links  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--objdir', default=os.path.join(T.TREE, 'game', 'client', 'obj_hud3'))
    ap.add_argument('--tu', type=int, action='append', default=[])
    ap.add_argument('--map', default=T.MAP)
    a = ap.parse_args()
    R = load_retail(T.RETAIL, maps=[a.map], targets=True)
    tus = {t['link_index']: t for t in json.load(open(T.MANIFEST))['tus']}
    T.apply_boundaries(tus)
    extras = T.extra_objects()
    for link, path in lane_links():
        if a.tu and link not in a.tu:
            continue
        on = T.objname(path)
        own = []
        for o in [on] + extras.get(link, []):
            p = os.path.join(a.objdir, o)
            if os.path.exists(p):
                own += obj_functions(p, refs=True)
        bysize = collections.defaultdict(list)
        for f in own:
            bysize[f['size']].append(f)
        for addr_s, size, name, conf, ev in tus[link]['functions']:
            addr = int(addr_s, 16)
            rb = retail_bytes(R, addr, size)
            loose = [f for f in bysize.get(size, []) if masked_eq(rb, f['code'], f['mask'])]
            if not loose:
                continue
            why = []
            for f in loose:
                bad, _ = target_misses(R, f, addr, rb)
                lit = literal_misses(R, f, rb)
                if not bad and not lit:
                    why = None
                    break
                why.append((f['name'], bad, lit))
            if why:
                print(f'{link} {addr_s} {size} {name or ""}')
                for n, bad, lit in why[:2]:
                    print(f'    ours {n}')
                    for b in bad:
                        print(f'      target {b}')
                    for l in lit:
                        print(f'      literal {l}')


if __name__ == '__main__':
    main()
