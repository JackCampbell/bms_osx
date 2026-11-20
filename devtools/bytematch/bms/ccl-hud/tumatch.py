#!/usr/bin/env python3
"""Per-TU match of the ccl-hud lane's objects against the retail client.so functions the client
manifest assigns to each TU.

usage: tumatch.py [--objdir DIR] [--tu LINK] [--list|--misses] [--json out]

For every retail function of a TU (address, size from manifest-client), the function is "covered"
when a compiled function of the same size in the TU's object, or a COMDAT in any object of OBJDIR,
passes fnmatch_named.strict_exact (masked bytes, call/data targets and literals; the 06:55 metric).
"masked" counts the older test (relocation-masked bytes only). "found" counts the TU object's own
compiled functions that are byte-exact anywhere in retail .text (name-independent), "named" those
whose client map name (high confidence, >= 0.9) is strictly exact at the named address.
"""
import argparse, collections, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes, masked_eq, find_all, strict_exact  # noqa: E402

TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3b'
MANIFEST = os.path.join(HERE, '..', 'manifest-client', 'client.manifest.json')
sys.path.insert(0, HERE)
from tus import lane_links  # noqa: E402


def apply_boundaries(tus):
    """boundaries.txt: "START END LINK" moves retail functions in [START, END) into LINK."""
    fn = os.path.join(HERE, 'boundaries.txt')
    if not os.path.exists(fn):
        return
    for line in open(fn):
        line = line.split('#')[0].split()
        if len(line) != 3:
            continue
        lo, hi, dst = int(line[0], 16), int(line[1], 16), int(line[2])
        moved = []
        for t in tus.values():
            keep = []
            for f in t['functions']:
                (moved if lo <= int(f[0], 16) < hi and t['link_index'] != dst else keep).append(f)
            t['functions'] = keep
        tus[dst]['functions'] = sorted(tus[dst]['functions'] + moved, key=lambda f: int(f[0], 16))


def objname(path):
    return os.path.basename(path)[:-4] + '.o'


def extra_objects():
    """extraobjs.txt: "LINK OBJ" adds OBJ's functions to LINK (files without static initializers, which the
    manifest can't see and merges into the preceding TU)."""
    out = collections.defaultdict(list)
    fn = os.path.join(HERE, 'extraobjs.txt')
    if os.path.exists(fn):
        for line in open(fn):
            line = line.split('#')[0].split()
            if len(line) == 2:
                out[int(line[0])].append(line[1])
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--objdir', default=os.path.join(TREE, 'game', 'client', 'obj_hud'))
    ap.add_argument('--tu', type=int, action='append', default=[])
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--misses', action='store_true')
    ap.add_argument('--json')
    ap.add_argument('--any', action='store_true', help='count matches from any function of any object')
    ap.add_argument('--map', default=MAP)
    a = ap.parse_args()
    R = load_retail(RETAIL, maps=[a.map], targets=True)
    m = json.load(open(MANIFEST))
    tus = {t['link_index']: t for t in m['tus']}
    apply_boundaries(tus)
    objs = {}
    for fn in sorted(os.listdir(a.objdir)):
        if fn.endswith('.o'):
            try:
                objs[fn] = obj_functions(os.path.join(a.objdir, fn), refs=True)
            except Exception as ex:
                print(f'skipping {fn}: {ex}', file=sys.stderr)
    comdat = collections.defaultdict(list)
    for fn, fl in objs.items():
        for f in fl:
            if a.any or (f['section'] != '.text' and not f['section'].startswith('.text.startup')):
                comdat[f['size']].append((fn, f))
    extras = extra_objects()
    tot = collections.Counter()
    out = []
    for link, path in lane_links():
        if a.tu and link not in a.tu:
            continue
        t = tus[link]
        on = objname(path)
        own = list(objs.get(on, []))
        for xo in extras.get(link, []):
            own += objs.get(xo, [])
        bysize = collections.defaultdict(list)
        for f in own:
            bysize[f['size']].append((on, f))
        c = collections.Counter()
        rows = []
        for addr_s, size, name, conf, ev in t['functions']:
            addr = int(addr_s, 16)
            rb = retail_bytes(R, addr, size)
            st, who = 'missing', ''
            for objn, f in bysize.get(size, []) + comdat.get(size, []):
                if masked_eq(rb, f['code'], f['mask']):
                    nm = f['name'] if objn == on else f'{objn}:{f["name"]}'
                    if strict_exact(R, f, addr, rb):
                        st, who = 'exact', nm
                        break
                    if st == 'missing':
                        st, who = 'strict', nm
            if st != 'missing':
                c['m'] += 1
                c['mb'] += size
            c['n'] += 1
            c['b'] += size
            if st == 'exact':
                c['x'] += 1
                c['xb'] += size
            rows.append(dict(addr=addr_s, size=size, status=st, map=name, conf=conf, ours=who))
        # name-independent found / named-exact over the TU object's own functions
        for f in own:
            if f['section'] != '.text':
                continue
            c['own'] += 1
            hits = find_all(R['text'], f['code'], f['mask'], limit=1)
            if hits:
                c['found'] += 1
            cands = R['names'].get(f['name'], [])
            hi = [v for v in cands if R['conf'][v] >= 0.9]
            if hi:
                c['named'] += 1
                for addr, size in hi:
                    if size == f['size'] and strict_exact(R, f, addr, retail_bytes(R, addr, size)):
                        c['named_x'] += 1
                        break
        tot.update(c)
        full = c['n'] == c['x']
        print(f"{link:4d} {os.path.basename(path)[:44]:44} cov {c['x']:4}/{c['n']:<4} {c['xb']:6}/{c['b']:<6} "
              f"found {c['found']:3}/{c['own']:<3} named {c['named_x']:3}/{c['named']:<3}{'  FULL' if full else ''}"
              f"{'  (masked %d)' % c['m'] if c['m'] != c['x'] else ''}")
        if a.list or a.misses:
            for r in rows:
                if a.list or r['status'] != 'exact':
                    print(f"     {r['addr']} {r['size']:6} {r['status']:7} {r['ours'][:50]:50} {r['map'] or ''}")
        out.append(dict(link=link, path=path, counts=dict(c), rows=rows))
    n, x, b, xb = tot['n'], tot['x'], tot['b'], tot['xb']
    print(f"TOTAL strict coverage {x}/{n} fns ({100.0 * x / max(n, 1):.1f}%) {xb}/{b} B ({100.0 * xb / max(b, 1):.1f}%) | "
          f"masked {tot['m']}/{n} {tot['mb']} B | "
          f"found {tot['found']}/{tot['own']} | named-exact {tot['named_x']}/{tot['named']} | "
          f"full TUs {sum(1 for o in out if o['counts']['n'] == o['counts'].get('x', 0))}/{len(out)}")
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
