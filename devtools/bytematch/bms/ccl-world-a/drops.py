#!/usr/bin/env python3
"""Why each strict drop fails: for every lane function that matches retail under masking but fails
strict_exact(), print the differing call/data targets and literals.
usage: drops.py <metric.json> [objdir]   (metric.json from lane.py metric --json)"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lane  # noqa: E402
fnm = lane.fnm
m = json.load(open(sys.argv[1]))
objdir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(lane.HERE, '../../../../game/client/obj_ccl')
R = fnm.load_retail(lane.RETAIL, maps=[lane.MAP], targets=True)
tus = {t['link']: t for t in lane.lane_tus()}
for r in m['rows']:
    if not r['strict_drops']:
        continue
    fns = fnm.obj_functions(os.path.join(objdir, lane.obj_name(tus[r['link']])), refs=True)
    for a in r['strict_drops']:
        addr = int(a, 16)
        size = next(f['size'] for f in tus[r['link']]['fns'] if f['addr'] == addr)
        rb = fnm.retail_bytes(R, addr, size)
        for fn in fns:
            if fn['size'] == size and fnm.masked_eq(rb, fn['code'], fn['mask']):
                print(r['link'], a, fn['name'][:70])
                for x in fnm.target_misses(R, fn, addr, rb)[0]:
                    print('    target', str(x)[:200])
                for x in fnm.literal_misses(R, fn, rb):
                    print('    literal', str(x)[:200])
                break
