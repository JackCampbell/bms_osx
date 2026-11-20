#!/usr/bin/env python3
"""Per-TU match of the lane's client objects against the retail functions the client manifest
assigns to each TU (briefs/crowbar-client-npc-weapons.txt).

usage: tumatch.py [--list|--misses] [--json out] [--tu SUBSTR] [--objdir DIR]

client.so is stripped and most Crowbar functions have no map name, so a retail function counts
as "found" when any function of any object in OBJDIR has the same size and relocation-masked
bytes identical to retail (fnmatch_named's masking). Names for the listing come from, in order:
names.tsv next to this script (ADDR<TAB>mangled name, assigned while writing the code), the
symbols lane's client.lnx.map, and retail vtable slots (layouts lane). A miss whose name one of
our functions defines is classified (same_ops / near / different) against that function.
"""
import argparse, collections, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'client'))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
from fnmatch_client import classify  # noqa: E402
import fnmatch_named as fm  # noqa: E402

TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3e'
VT = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'
LIST = '/Volumes/Storage/sco/bms-survey/briefs/crowbar-client-npc-weapons.txt'
MANIFEST = os.path.join(TREE, 'devtools/bytematch/bms/manifest-client/client.manifest.json')
CLONE = re.compile(r'\.(part|isra|constprop)\.\d+')




RENAMED = {246: "game/client/c_stickybolt.cpp", 244: "game/client/fx_tracer.cpp", 245: "game/client/bms/bms_gib_manager_client.cpp", 232: "game/client/bms/c_npc_xenturret.cpp", 281: "game/client/bms/te_brassejectmanager.cpp", 201: "game/client/bms/c_bms_clientragdoll.cpp", 223: "game/client/bms/c_npc_gargantua.cpp"}


WEAPONS = os.path.join(HERE, 'weapons.txt')
HUD = os.path.join(HERE, 'hud.txt')
# manifest entries that belong to another TU (no static initializer to mark the boundary)
EXCLUDE = {0x4558d0}  # TU 308's ammo HUD boot-up (HudAmmoBootUp, bms-ccl-hud)
# retail functions the manifest gives to the previous TU (bms-ccl-hud boundaries.txt)
ADD = {307: [('0x450cb0', 214, '_Z24HudWeaponSelectionBootUpv', 1, 'TU 291 boot phase 3')]}
# brief TUs that belong to another lane (COMMON.md Lanes): link 210 c_bms_player.cpp is bms-ccl-world-a-r2's
OTHER_LANE = {210}


def lane_tus(which='brief'):
    out = []
    files = {'brief': [LIST], 'weapons': [WEAPONS], 'hud': [HUD], 'all': [LIST, WEAPONS, HUD]}[which]
    for l in (l for f in files for l in open(f)):
        if not l.strip():
            continue
        path, rest = l.split('\t', 1)
        link = int(re.search(r'link (\d+)', rest).group(1))
        if link in OTHER_LANE:
            continue
        out.append((link, RENAMED.get(link, path.strip())))
    return out


def names():
    nm = {}
    for line in open(MAP):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t')
        nm.setdefault(int(f[0], 16), (f[1], float(f[3]) if len(f) > 3 and f[3] else 1.0))
    vt = json.load(open(VT))['classes']
    for cls, c in vt.items():
        for t in c.get('tables', []):
            for i, (a, s) in enumerate(zip(t['addrs'], t['slots'])):
                if a and a.startswith('0x'):
                    v = int(a, 16)
                    if v not in nm or nm[v][1] < 0.9:
                        nm[v] = (f'{cls}::slot{i}' if s.startswith('sub_') else s, 0.5 if s.startswith('sub_') else 0.8)
    p = os.path.join(HERE, 'names.tsv')
    if os.path.exists(p):
        for line in open(p):
            if line.strip() and not line.startswith('#'):
                a, n = line.rstrip('\n').split('\t')[:2]
                nm[int(a, 16)] = (n, 2.0)
    return nm


def demangle(ns):
    r = subprocess.run(['c++filt'], input='\n'.join(ns), capture_output=True, text=True)
    return r.stdout.split('\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--misses', action='store_true')
    ap.add_argument('--json')
    ap.add_argument('--tu', default='')
    ap.add_argument('--set', choices=['brief', 'weapons', 'hud', 'all'], default='brief',
                    help='TU list: the brief (40 TUs), the weapon slots (weapons.txt), hud.txt, or all')
    ap.add_argument('--no-strict', dest='strict', action='store_false',
                    help='diagnostics only: masked bytes without the matcher\'s target and literal checks')
    ap.add_argument('--objdir', default=os.path.join(TREE, 'game', 'client', 'obj_ccl'))
    a = ap.parse_args()
    R = fm.load_retail(RETAIL, [MAP], targets=a.strict)
    NM = names()
    bysize = collections.defaultdict(list)
    byname = collections.defaultdict(list)
    for fn in sorted(os.listdir(a.objdir)):
        if fn.endswith('.o'):
            try:
                fns = fm.obj_functions(os.path.join(a.objdir, fn), refs=a.strict)
            except Exception as ex:
                print(f'skipping {fn}: {ex}', file=sys.stderr)
                continue
            for f in fns:
                f['obj'] = fn
                bysize[f['size']].append(f)
                byname[f['name']].append(f)
                byname[CLONE.sub(r'.\1', f['name'])].append(f)
    man = {t['link_index']: t for t in json.load(open(MANIFEST))['tus']}
    tot = collections.Counter()
    out = []
    for link, path in lane_tus(a.set):
        if a.tu not in path:
            continue
        t = man[link]
        c = collections.Counter()
        rows = []
        for addr_s, size, mname, conf, ev in ADD.get(link, []) + t['functions']:
            addr = int(addr_s, 16)
            if addr in EXCLUDE:
                continue
            rb = fm.retail_bytes(R, addr, size)
            hit = next((f for f in bysize.get(size, []) if fm.strict_exact(R, f, addr, rb)), None)
            n, nc = NM.get(addr, (mname, conf or 0))
            st, cls = ('exact', hit['name']) if hit else ('missing', '')
            if not hit and n:
                cand = byname.get(n) or byname.get(CLONE.sub(r'.\1', n))
                if cand:
                    of = cand[0]
                    st = 'diff'
                    cls = ('sizediff_' if of['size'] != size else '') + classify(of['code'], rb) + f' ours={of["size"]}'
            c['n'] += 1
            c['b'] += size
            if hit:
                c['x'] += 1
                c['xb'] += size
            rows.append(dict(addr=addr_s, size=size, status=st, cls=cls, name=n or '', ev=ev))
        tot.update(c)
        full = c['n'] == c['x']
        print(f"{link:4} {os.path.basename(path):44} {c['x']:4}/{c['n']:<4} {c['xb']:7}/{c['b']:<7}{'  FULL' if full else ''}")
        if a.list or a.misses:
            sel = [r for r in rows if a.list or r['status'] != 'exact']
            dm = demangle([r['name'] if r['status'] != 'exact' or not r['cls'] else r['cls'] for r in sel])
            for r, d in zip(sel, dm):
                print(f"    {r['addr']} {r['size']:6} {r['status']:7} {r['cls'][:40] if r['status'] != 'exact' else '':40} {d}")
        out.append(dict(link=link, file=path, counts=dict(c), rows=rows))
    n, x, b, xb = tot['n'], tot['x'], tot['b'], tot['xb']
    print(f"TOTAL {x}/{n} fns ({100.0 * x / max(n, 1):.1f}%) {xb}/{b} B ({100.0 * xb / max(b, 1):.1f}%) | "
          f"full TUs {sum(1 for o in out if o['counts']['n'] == o['counts'].get('x', 0))}/{len(out)}")
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
