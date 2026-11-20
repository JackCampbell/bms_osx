#!/usr/bin/env python3
"""Lane metric: match the manifest's functions of each lane TU against our compiled objects.

usage: tumatch.py [--obj DIR] [--list] [--json OUT] [--all] [TU-substring ...]
Without TU arguments, every file of the lane list (LANE_LIST) except MOVED_OUT is measured. For each TU the
manifest's functions (own .text and COMDAT tail, static initializer included) are looked up by
mangled name in our objects (the TU's own object first, then any object in --obj) and compared
relocation-masked at the retail address. A TU is "exact" when all its functions are.
--list prints every non-exact function with its status (missing / sizediff / same_ops / ...).
"""
import re, argparse
import collections
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes, masked_eq, strict_exact, classify  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
MANIFEST = os.path.join(HERE, '..', 'manifest-server', 'server.manifest.json')
LANE_LIST = os.environ.get('LANE_LIST', '/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-world.txt')
# Manifest corrections: (from TU, to TU, lo, hi) moves the functions at srv addresses [lo, hi).
MOVES = [
    # archive member whose own .text the manifest merged into qsort_s
    ('tier1/qsort_s.cpp', 'tier1/exprevaluator.cpp', 0xba15f0, 0xba3670),
    # the CServerGameTags registration and CBMSDMMapEntityFilter belong to bms_dm_entityfilter
    ('game/server/bms/inboundtramhack.cpp', 'game/server/bms/bms_dm_entityfilter.cpp', 0x66d640, 0x66d780),
    # bms_bot_temp's text starts with its CServerGameTags registration and BotPutInServer
    ('game/server/bms/bms_auto_map_loader.cpp', 'game/server/bms/bms_bot_temp.cpp', 0x5dcfe0, 0x5dd190),
    # bms_client's and bms_game_instance_data's text precede bms_hitgroup_special's DoHitBoxGroupSpecial
    ('game/server/bms/bms_hitgroup_special.cpp', 'game/server/bms/bms_client.cpp', 0x5dec50, 0x5df330),
    ('game/server/bms/bms_hitgroup_special.cpp', 'game/server/bms/bms_game_instance_data.cpp', 0x5df330, 0x5e1910),
    # IDirectorSpawnObject's inline destructor is director_spawn_object's COMDAT tail
    ('game/server/bms/cratespewmanager.cpp', 'game/server/bms/coop/director_spawn_object.cpp', 0x636eb0, 0x636f00),
]
# Lane-list TUs now owned by the weapons lanes (COMMON.md 'Lanes'); left out of the metric unless --all.
MOVED_OUT = {
    'game/server/bms/bms_mp_statistics.cpp', 'game/server/bms/env_xen_portal.cpp',
    'game/server/bms/bms_pickup_controller.cpp', 'game/server/bms/misc_marionettist.cpp',
    'game/server/bms/env_tram_screen.cpp', 'game/server/bms/bms_tracerbullet.cpp',
    'game/server/bms/func_minefield.cpp', 'game/server/bms/animated_follower.cpp',
    'game/server/bms/func_bm_tracktrain.cpp', 'game/server/bms/achievementsystem.cpp',
}


# GCC numbers .part/.isra/.constprop clones per TU; the number is not part of the code.
CLONE = re.compile(r'(\.(?:part|isra|constprop))\.\d+')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(TREE, 'game', 'server', 'obj_cbw'))
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--json')
    ap.add_argument('--all', action='store_true', help='include the MOVED_OUT TUs')
    ap.add_argument('--loose', action='store_true',
                    help='diagnostics only: masked bytes alone (no call/data target or literal check)')
    ap.add_argument('tus', nargs='*')
    a = ap.parse_args()
    d = json.load(open(MANIFEST))
    ff = d['function_fields']
    lane = [l.strip() for l in open(LANE_LIST) if l.strip()]
    if not a.all:
        lane = [l for l in lane if l not in MOVED_OUT]
    tus = [t for t in d['tus'] if t['file'] in lane]
    if a.tus:
        tus = [t for t in tus if any(s in t['file'] for s in a.tus)]
    R = load_retail(RETAIL, targets=not a.loose)
    objs = {}
    if os.path.isdir(a.obj):
        for fn in sorted(os.listdir(a.obj)):
            if fn.endswith('.o'):
                objs[fn[:-2]] = os.path.join(a.obj, fn)
    cache = {}

    def funcs(o):
        if o not in cache:
            try:
                cache[o] = {}
                for f in obj_functions(o, refs=not a.loose):
                    cache[o][f['name']] = f
                    cache[o].setdefault(CLONE.sub(r'\1', f['name']), f)
            except Exception:
                cache[o] = {}
        return cache[o]

    allf = None
    tot = collections.Counter()
    out = []
    byfile = {t['file']: t for t in d['tus']}
    for src, dst, lo, hi in MOVES:
        moved = [r for r in byfile[src]['functions'] if lo <= r[0] < hi]
        byfile[src]['functions'] = [r for r in byfile[src]['functions'] if not lo <= r[0] < hi]
        byfile[dst]['functions'] = sorted(byfile[dst]['functions'] + moved, key=lambda r: r[0])
    for t in tus:
        base = os.path.splitext(os.path.basename(t['file']))[0]
        own = funcs(objs[base]) if base in objs else {}
        n = ne = b = be = 0
        miss = []
        for row in t['functions']:
            f = dict(zip(ff, row))
            n += 1
            b += f['size']
            ours = own.get(f['name']) or own.get(CLONE.sub(r'\1', f['name']))
            if ours is None and own:
                if allf is None:
                    allf = {}
                    for o in objs.values():
                        for k, v in funcs(o).items():
                            allf.setdefault(k, v)
                ours = allf.get(f['name'])
            rb = retail_bytes(R, f['srv'], f['size'])
            if ours is None:
                st = 'missing'
            elif ours['size'] == f['size'] and strict_exact(R, ours, f['srv'], rb):
                st = 'exact'
            elif ours['size'] == f['size'] and masked_eq(rb, ours['code'], ours['mask']):
                st = 'wrong_target_or_literal'
            else:
                st = ('sizediff_' if ours['size'] != f['size'] else '') + classify(ours['code'], rb)
            if st == 'exact':
                ne += 1
                be += f['size']
            else:
                miss.append((f['srv'], f['size'], st, f['phase'], f['dem'], ours['size'] if ours else 0))
        tot.update(fn=n, fe=ne, b=b, be=be, tu=1, tue=int(n == ne))
        out.append(dict(file=t['file'], n=n, exact=ne, bytes=b, bytes_exact=be, miss=miss))
        print(f"{'OK ' if n == ne else '   '}{ne:4}/{n:<4} {be:7}/{b:<7} {t['file']}")
        if a.list:
            for m in miss:
                print(f"      {m[0]:#x} {m[1]:6} {m[2]:22} {m[3]:5} {m[4]}")
    pct = lambda x, y: 100.0 * x / y if y else 0
    print(f"TOTAL TUs exact {tot['tue']}/{tot['tu']}  functions {tot['fe']}/{tot['fn']} ({pct(tot['fe'], tot['fn']):.1f}%)"
          f"  bytes {tot['be']}/{tot['b']} ({pct(tot['be'], tot['b']):.1f}%)")
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
