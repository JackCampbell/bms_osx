#!/usr/bin/env python3
"""Per-TU match of the lane's client objects against the retail functions the client manifest
assigns to each TU (briefs/crowbar-client-shared.txt).

usage: tumatch.py [--list|--misses] [--json out] [--tu SUBSTR] [--objdir DIR]

client.so is stripped and most Crowbar functions have no map name, so a retail function counts
as "found" when any function of any object in OBJDIR passes the matcher's strict test against it
(fnmatch_named.strict_exact: masked bytes, call/data targets and literals; 06:55 metric). The
masked-only count is printed after it as "masked". Names for the listing come from, in order:
names.tsv next to this script (ADDR<TAB>mangled name, assigned while writing the code), the
symbols lane's client.lnx.map, and retail vtable slots (layouts lane). A miss whose name one of
our functions defines is classified (same_ops / near / different) against that function.
"""
import argparse, collections, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))


def _matcher():
    """linux/fnmatch_named.py once it has strict_exact(); until then bms-symbols-r3's version."""
    import importlib.util
    path = os.path.join(TREE, 'devtools/bytematch/bms/linux/fnmatch_named.py')
    if 'def strict_exact' not in open(path).read():
        path = '/Volumes/Storage/sco/bms-survey/ccl-shared-scratch/fnmatch_named_symbols_r3.py'
        if not os.path.exists(path):
            src = subprocess.run(['git', '-C', TREE, 'show', 'bms-symbols-r3:devtools/bytematch/bms/linux/fnmatch_named.py'],
                                 capture_output=True, check=True).stdout
            open(path, 'wb').write(src)
    spec = importlib.util.spec_from_file_location('fnmatch_named', path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


FNM = _matcher()
load_retail, obj_functions, retail_bytes, classify = FNM.load_retail, FNM.obj_functions, FNM.retail_bytes, FNM.classify
strict_exact = FNM.strict_exact

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = os.environ.get('MAP', '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3g')
VT = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'
LIST = '/Volumes/Storage/sco/bms-survey/briefs/crowbar-client-shared.txt'
MANIFEST = os.path.join(TREE, 'devtools/bytematch/bms/manifest-client/client.manifest.json')
CLONE = re.compile(r'\.(part|isra|constprop)\.\d+')


def masked_eq(rb, code, mask):
    return len(rb) == len(code) and all(m == 0 or a == b for a, b, m in zip(rb, code, mask))


RENAMED = {}

# Retail ranges the manifest's segmentation gave to a neighbouring TU: link -> [lo, hi).
# 24: RestartMainSequence (0x27e0e0) to the anim state's first manifest function; the manifest
# put them at the end of 22 (beam_shared). 42: BotAIAnimationLayer's three RecvProxies (end of 40).
# 31: IBlackMesaRagdollManager's dtors and CBlackMesaRagdollManager's in-class getters (end of 30).
# 55: C_FuncSimpleLadder's Spawn, two debug-overlay virtuals and YouForgot... (end of 54).
# 36: CBlackMesaKillStreaks' Name/Init/LevelInitPreEntity/LevelShutdownPreEntity (the manifest gave them to 32).
# 71: init_0071's code (grab controller, CInterpolatedVarArray<Vector> instances), which the manifest
# appended to 70 because 71 only had its static initializer.
# 56/57/58: each detonator class's GetDataDescMap and YouForgotToImplementOrDeclareClientClass (vtable slots 15/16)
# open its TU; the manifest gave them to the previous TU. 59: C_BM_GameRulesStateBase's in-class virtuals (its vtable),
# which the manifest appended to 58.
MOVED = {71: (0x2b79f0, 0x2bb810), 36: (0x2988b0, 0x2989d0), 24: (0x27e0d0, 0x27f420), 42: (0x29da90, 0x29dc50), 31: (0x2951f0, 0x295270),
         55: (0x2a4770, 0x2a47b0), 56: (0x2a4c50, 0x2a4c80), 57: (0x2a5a60, 0x2a5a90), 58: (0x2a67c0, 0x2a67f0),
         59: (0x2a78b0, 0x2a7bc0)}
# TUs owned by the lane but not in the brief's list: 71 from 08:33 (COMMON.md Lanes).
EXTRA_TUS = [(71, 'game/client/bms/tentacle_spine_solver.cpp')]
# Manifest entries that are alignment padding, not functions.
NOT_FUNCTIONS = {0x2a3181}


def lane_tus(brief=None):
    out = []
    for l in open(brief or LIST):
        if not l.strip():
            continue
        path, rest = l.split('\t', 1)
        link = int(re.search(r'link (\d+)', rest).group(1))
        out.append((link, RENAMED.get(link, path.strip())))
    return sorted(out + ([] if brief else EXTRA_TUS))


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
    ap.add_argument('--objdir', default=os.path.join(TREE, 'game', 'client', 'obj_ccls'))
    ap.add_argument('--brief', help="another lane's TU list (briefs/crowbar-client-<lane>.txt) instead of ours")
    a = ap.parse_args()
    R = load_retail(RETAIL, maps=[MAP], targets=True)
    NM = names()
    bysize = collections.defaultdict(list)
    byname = collections.defaultdict(list)
    for fn in sorted(os.listdir(a.objdir)):
        if fn.endswith('.o'):
            try:
                fns = obj_functions(os.path.join(a.objdir, fn), refs=True)
            except Exception as ex:
                print('skipping %s: %s' % (fn, ex), file=sys.stderr)
                continue
            for f in fns:
                f['obj'] = fn
                bysize[f['size']].append(f)
                byname[f['name']].append(f)
                byname[CLONE.sub(r'.\1', f['name'])].append(f)
    man = {t['link_index']: t for t in json.load(open(MANIFEST))['tus']}
    for link, (lo, hi) in MOVED.items():
        moved = [f for t in man.values() for f in t['functions'] if lo <= int(f[0], 16) < hi]
        for t in man.values():
            t['functions'] = [f for f in t['functions'] if not lo <= int(f[0], 16) < hi]
        man[link]['functions'] = sorted(moved + man[link]['functions'], key=lambda f: int(f[0], 16))
    tot = collections.Counter()
    out = []
    for link, path in lane_tus(a.brief):
        if a.tu not in path:
            continue
        t = man[link]
        c = collections.Counter()
        rows = []
        for addr_s, size, mname, conf, ev in t['functions']:
            addr = int(addr_s, 16)
            if addr in NOT_FUNCTIONS:
                continue
            rb = retail_bytes(R, addr, size)
            loose = [f for f in bysize.get(size, []) if masked_eq(rb, f['code'], f['mask'])]
            hit = next((f for f in loose if strict_exact(R, f, addr, rb)), None)
            n, nc = NM.get(addr, (mname, conf or 0))
            st, cls = ('exact', hit['name']) if hit else ('missing', '')
            if not hit and loose:
                st, cls = 'strict', 'masked-exact, target/literal differs: ' + loose[0]['name']
            if loose:
                c['m'] += 1
                c['mb'] += size
            if not hit and not loose and n:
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
        print(f"{link:4} {os.path.basename(path):44} {c['x']:4}/{c['n']:<4} {c['xb']:7}/{c['b']:<7}{'  FULL' if full else ''}"
              f"{'  (masked %d)' % c['m'] if c['m'] != c['x'] else ''}")
        if a.list or a.misses:
            sel = [r for r in rows if a.list or r['status'] != 'exact']
            dm = demangle([r['name'] if r['status'] != 'exact' or not r['cls'] else r['cls'] for r in sel])
            for r, d in zip(sel, dm):
                print(f"    {r['addr']} {r['size']:6} {r['status']:7} {r['cls'][:40] if r['status'] != 'exact' else '':40} {d}")
        out.append(dict(link=link, file=path, counts=dict(c), rows=rows))
    n, x, b, xb = tot['n'], tot['x'], tot['b'], tot['xb']
    print(f"TOTAL {x}/{n} fns ({100.0 * x / max(n, 1):.1f}%) {xb}/{b} B ({100.0 * xb / max(b, 1):.1f}%) | "
          f"full TUs {sum(1 for o in out if o['counts']['n'] == o['counts'].get('x', 0))}/{len(out)} | "
          f"masked-only {tot['m']} fns {tot['mb']} B")
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
