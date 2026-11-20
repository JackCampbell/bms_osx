#!/usr/bin/env python3
"""Lane metric for the stripped client.so: retail-byte coverage of each lane TU by our objects.

usage: tumatch.py [--obj DIR] [--list] [--json OUT] [--masked] [TU-substring ...]

The TU list is files.tsv next to this script (link index, source path). For each TU the client
manifest gives the retail functions (address, size) at that link slot. Every function of our
object (game/client/<obj dir>/<basename>.o) is compared with the retail functions of the same size
inside the TU by linux/fnmatch_named.py's strict_exact() (relocation-masked bytes, plus every call,
jump and GOT reference naming retail's target and every string/constant equal; COMMON 06:55), with
the .r3e client map; --masked compares masked bytes only. Each retail function is claimed once:

  found     our function is strict-exact at a retail function of the TU
  strict-only miss  masked-exact at a retail function of the TU but a target or literal differs
            (--list prints which)
  elsewhere byte-exact only outside the TU's manifest range (COMDAT placed by another TU, or the
            manifest boundary is off)
  named     found at the address the client map gives our function's name (named-exact, second
            metric; the map's client names are partly circular, see COMMON.md)

A TU is "exact" when every retail function of it is found.
--list prints the uncovered retail functions (address, size, map name) and our unmatched
functions with the closest same-size retail candidate and its classification.
"""
import argparse
import collections
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
from fnmatch_named import (load_retail, obj_functions, retail_bytes, masked_eq, strict_exact,  # noqa: E402
                           target_misses, literal_misses, classify, find_all)

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3e'
MANIFEST = os.path.join(HERE, '..', 'manifest-client', 'client.manifest.json')
FILES = os.path.join(HERE, 'files.tsv')
# Manifest boundary corrections: (retail address, size, from link, to link or None to drop).
# Each TU starts with the 7-byte YouForgotToImplementOrDeclareClientClass() of its first
# ClientClass (vtable slot 16 of its classes); the manifest gave it to the previous TU.
MOVES = [
    (0x4e8f10, 7, 342, 343),
    (0x518320, 7, 361, 362),
    (0x5185f0, 7, 362, 363),
    (0x518531, 15, 362, None),   # jmp + nop padding after OnDataChanged, not a function
    (0x51b3e0, 7, 365, 366),
    (0x51bdd0, 7, 366, 367),     # C_FuncOccluder slot 16
    (0x5a2df0, 7, 455, 456),
    (0x4fa200, 247, 351, 352),   # CSMPrecache::ClientEffectRegister::Cache
    (0x4fa300, 7, 351, 352),     # C_CascadeLight slot 16
    (0x52ac50, 7, 378, 379),
    (0x533370, 7, 379, 380),
    (0x535ab0, 7, 380, 381),
    (0x533431, 15, 380, None),   # jmp + nop padding after C_NewXogVolume::DrawModel
    (0x6768b0, 37, 545, 546),    # newrenderer.cpp's shadow face qsort comparator (first function of the TU)
]
# Range corrections: (lo, hi, from link, to link) moves every function in [lo, hi).
RANGE_MOVES = [
    (0x5bbe60, 0x5bd380, 467, 468),   # episodic_screenspaceeffects methods, merged into entity_client_tools
    (0x66c7e0, 0x66c8d0, 543, 545),   # CNewPostProcess Init/PostInit/LevelInitPostEntity/LevelShutdownPreEntity/Shutdown
    (0x65fea0, 0x660110, 532, 533),   # Steam Input analog helper and the two command lookups (after in_mouse's ConVar_m_pitch COMDATs)
]


def lane_tus():
    """[(link, source path)] from files.tsv."""
    lane = []
    for line in open(FILES):
        f = line.split()
        if f and f[0].isdigit():
            lane.append((int(f[0]), f[1]))
    return lane


def manifest():
    """{link: manifest TU} with MOVES and RANGE_MOVES applied."""
    d = json.load(open(MANIFEST))
    bylink = {int(t['link_index']): t for t in d['tus']}
    for lo, hi, src, dst in RANGE_MOVES:
        moved = [f for f in bylink[src]['functions'] if lo <= int(f[0], 16) < hi]
        bylink[src]['functions'] = [f for f in bylink[src]['functions'] if not lo <= int(f[0], 16) < hi]
        bylink[dst]['functions'] = sorted(bylink[dst]['functions'] + moved, key=lambda f: int(f[0], 16))
    for addr, size, src, dst in MOVES:
        h = '%#x' % addr
        bylink[src]['functions'] = [f for f in bylink[src]['functions'] if f[0] != h]
        if dst is not None:
            bylink[dst]['functions'] = sorted(bylink[dst]['functions'] + [[h, size, None, 0.0, 'move']],
                                             key=lambda f: int(f[0], 16))
    return bylink


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(TREE, 'game', 'client', 'obj_cclb'))
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--json')
    ap.add_argument('--masked', action='store_true',
                    help='diagnostics only: masked bytes, without the matcher\'s target and literal checks')
    ap.add_argument('tus', nargs='*')
    a = ap.parse_args()
    bylink = manifest()
    lane = lane_tus()
    if a.tus:
        lane = [x for x in lane if any(s in x[1] for s in a.tus)]
    R = load_retail(RETAIL, [MAP], targets=not a.masked)
    ex = (lambda f, ad, rb: masked_eq(rb, f['code'], f['mask'])) if a.masked else \
        (lambda f, ad, rb: strict_exact(R, f, ad, rb))
    objs = {}
    for link, path in lane:
        base = os.path.splitext(os.path.basename(path))[0]
        objp = os.path.join(a.obj, base + '.o')
        objs[link] = obj_functions(objp, refs=not a.masked) if os.path.exists(objp) else []
        if not a.masked:
            for f in objs[link]:
                if f['bind'] != 'STB_LOCAL':
                    R['T']['ours'].setdefault(f['name'], (f['code'], f['mask']))
    tot = collections.Counter()
    out = []
    for link, path in lane:
        t = bylink[link]
        rf = [(int(f[0], 16), f[1], f[2]) for f in t['functions']]
        ours = objs[link]
        rbytes = {ad: retail_bytes(R, ad, sz) for ad, sz, _ in rf}
        bysize = collections.defaultdict(list)
        for ad, sz, _ in rf:
            bysize[sz].append(ad)
        claimed = {}
        unmatched = []
        named = elsewhere = strictfail = 0
        for f in ours:
            hit = None
            masked_hit = False
            for ad in bysize.get(f['size'], ()):
                if ad not in claimed and masked_eq(rbytes[ad], f['code'], f['mask']):
                    masked_hit = True
                    if ex(f, ad, rbytes[ad]):
                        hit = ad
                        break
            nm = R['names'].get(f['name'])
            if nm:
                named += any(v[1] == f['size'] and ex(f, v[0], retail_bytes(R, v[0], v[1])) for v in nm)
            if hit is not None:
                claimed[hit] = f['name']
                continue
            if masked_hit:
                strictfail += 1
                f['strictfail'] = True
            elif find_all(R['text'], f['code'], f['mask'], limit=1):
                elsewhere += 1
                f['elsewhere'] = True
            unmatched.append(f)
        n, b = len(rf), sum(sz for _, sz, _ in rf)
        ne = len(claimed)
        be = sum(sz for ad, sz, _ in rf if ad in claimed)
        tot.update(fn=n, fe=ne, b=b, be=be, tu=1, tue=int(n == ne), ours=len(ours), named=named, elsewhere=elsewhere,
                   strictfail=strictfail)
        print(f"{'OK ' if n == ne else '   '}{ne:4}/{n:<4} {be:7}/{b:<7} ours {len(ours):4} named {named:4} "
              f"elsewhere {elsewhere:3} strict-only miss {strictfail:2}  {link:4} {path}")
        miss = [(ad, sz, nm) for ad, sz, nm in rf if ad not in claimed]
        if a.list:
            for ad, sz, nm in miss:
                print(f"      retail {ad:#x} {sz:6} {nm or ''}")
            for f in unmatched:
                cands = [ad for ad, sz, _ in rf if sz == f['size'] and ad not in claimed]
                if f.get('elsewhere') or (f['bind'] == 'STB_WEAK' and not cands):
                    continue
                note = 'elsewhere' if f.get('elsewhere') else ''
                if f.get('strictfail'):
                    for ad in cands:
                        if masked_eq(rbytes[ad], f['code'], f['mask']):
                            bad, _ = target_misses(R, f, ad, rbytes[ad])
                            bad += literal_misses(R, f, rbytes[ad])
                            note += f" ~{ad:#x} strict: " + '; '.join(f'+{k:#x} {kind} {o} != {r} ({why})'
                                                                     for k, kind, o, r, why in bad)
                            break
                elif cands:
                    note += f" ~{cands[0]:#x} {classify(f['code'], rbytes[cands[0]])}"
                print(f"      ours   {f['size']:6} {f['name']} {note}")
        out.append(dict(link=link, file=path, n=n, exact=ne, bytes=b, bytes_exact=be, ours=len(ours),
                        named=named, claimed={hex(k): v for k, v in claimed.items()},
                        miss=[(hex(x[0]), x[1], x[2]) for x in miss]))
    pct = lambda x, y: 100.0 * x / y if y else 0
    print(f"TOTAL TUs exact {tot['tue']}/{tot['tu']}  retail functions found {tot['fe']}/{tot['fn']} "
          f"({pct(tot['fe'], tot['fn']):.1f}%)  bytes {tot['be']}/{tot['b']} ({pct(tot['be'], tot['b']):.1f}%)  "
          f"ours {tot['ours']} named-exact {tot['named']} elsewhere {tot['elsewhere']}"
          f"{'' if a.masked else ' strict-only misses %d' % tot['strictfail']}  ({'masked' if a.masked else 'strict'})")
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
