"""Port names onto stripped Black Mesa Windows modules: python run_win.py <module> [...]  (or 'all')

Reference: the same-build Linux module (Itanium ABI, same source). For modules with an unstripped
_srv twin that twin is used directly (full .symtab names); otherwise the stripped .so with the names
from out/<build>/<mod>.lnx.json at confidence >= REF_MIN_CONF. Matching uses match.Matcher (MSVC vtable
rules, CRT anchors from the VS2013 libcmt/libcpmt, unique strings, call graph, tokens).
Outputs to out/<build>/: <mod>.win.json/.csv, <mod>.win.map, <mod>.win.retail.map, <mod>.win.stats.json."""
import collections, csv, json, os, sys, time
import bmscfg
from elf_img import ELFImage
from pe_img import PEImage
from feats import extract
from match import Matcher
import objanchor
import run_lnx
from run_lnx import TIER, feats_of, cached, file_key

REF_MIN_CONF = float(os.environ.get('REF_MIN_CONF', '0.7'))
# Windows module -> Linux reference (relative to LNX_ROOT); None = stripped twin + Linux map names
WIN_REF = {'tier0': 'bin/libtier0_srv.so', 'vstdlib': 'bin/libvstdlib_srv.so',
           'scenefilecache': 'bin/scenefilecache_srv.so', 'soundemittersystem': 'bin/soundemittersystem_srv.so',
           'datacache': 'bin/datacache_srv.so', 'studiorender': 'bin/studiorender_srv.so',
           'materialsystem': 'bin/materialsystem_srv.so', 'server': 'bms/bin/server_srv.so',
           'vphysics': 'bin/vphysics_srv.so', 'replay': 'bin/replay_srv.so', 'dedicated': 'bin/dedicated_srv.so',
           'shaderapiempty': 'bin/shaderapiempty_srv.so'}


def obj_sections():
    import glob, hashlib, pickle
    files = sorted(objanchor.LIBS + [p for d in objanchor.OBJ_DIRS for p in glob.glob(f'{d}/*.obj')])
    sig = hashlib.sha1(repr([(p, os.path.getsize(p)) for p in files if os.path.exists(p)]).encode()).hexdigest()[:12]
    return cached(f'objsecs-{sig}', objanchor.load_sections)


def reference(mod):
    rel = WIN_REF.get(mod)
    if rel:
        path = f'{bmscfg.LNX_ROOT}/{rel}'
        M = ELFImage(path)
        names = None
    else:
        path = bmscfg.lnx(mod)
        M = ELFImage(path)
        rows = json.load(open(f'{bmscfg.OUT}/{mod}.lnx.json'))
        names = {int(r['address'], 16): (r['name'], r.get('demangled') or r['name']) for r in rows
                 if r.get('name') and r.get('confidence', 0) >= REF_MIN_CONF and not r['third_party']}
    M.prepare()
    M.as_reference(names)
    M.obj_of = synth_objects(M, mod)
    return M, path


def synth_objects(M, mod):
    """Object file per reference function: the compiled reference's object (link map) or the HL2 macOS
    object of the same mangled name, then runs between two functions of the same object (link order
    keeps an object's functions together)."""
    import cref
    by = {}
    if cref.available(mod):
        R = run_lnx.load_ref('cref', mod)[0]
        for a, f in R.funcs.items():
            if f.mangled and a in R.obj_of:
                by.setdefault(f.mangled, R.obj_of[a])
    if bmscfg.mac(mod):
        from macho_img import MachImage
        H = MachImage(bmscfg.mac(mod))
        for a, f in H.funcs.items():
            if f.mangled and a in H.obj_of:
                by.setdefault(f.mangled[1:], H.obj_of[a])
    if not by:
        return {}
    st = sorted(M.funcs)
    obj = {a: by.get(M.funcs[a].mangled) for a in st if M.funcs[a].mangled}
    obj = {a: o for a, o in obj.items() if o}
    known = [a for a in st if a in obj]
    import bisect
    for a in st:
        if a in obj:
            continue
        i = bisect.bisect_left(known, a)
        if 0 < i < len(known) and obj[known[i - 1]] == obj[known[i]]:
            obj[a] = obj[known[i - 1]]
    return obj


def out_name(info, M):
    """(Itanium name of the Linux/HL2 counterpart, or the MSVC name for CRT/object-only matches, demangled)."""
    if 'ref_name' in info:
        if info['ref_name']:
            return info['ref_name'], info.get('ref_dem') or info['ref_name']
    elif info['m'] is not None and M.funcs[info['m']].mangled:
        return M.funcs[info['m']].mangled, M.funcs[info['m']].name
    if info['msvc']:
        return info['msvc'], info.get('msvc_dem') or info['msvc']
    return None, None


def second_pass(mod, W, wf, crt, hits, mt1):
    """Seed a run against the HL2 macOS reference with the first pass (same-build Linux reference)."""
    from macho_img import MachImage
    H = MachImage(bmscfg.mac(mod))
    H.prepare()
    hf = feats_of(H, bmscfg.mac(mod), 'mac')
    by = {}
    for a, f in H.funcs.items():
        if f.mangled:
            by.setdefault(f.mangled[1:], a)
    mt = Matcher(W, H, wf, hf, crt)
    for t, i in mt1.t2m.items():
        nm = i['msvc'] if i['m'] is None else (mt1.M.funcs[i['m']].mangled or None)
        if i['m'] is not None and not mt1.M.funcs[i['m']].mangled:
            nm = None
        m = by.get(nm) if nm else None
        ok = mt.commit(t, m if m is not None and mt.free_m(m) else None, i['conf'], i['method'], i['ev'],
                       i['aliases'], msvc=i['msvc'])
        if ok:
            mt.t2m[t]['ref_name'] = nm
            mt.t2m[t]['ref_dem'] = mt1.M.funcs[i['m']].name if i['m'] is not None else None
    n0 = len(mt.t2m)
    mt.run(obj_hits=hits)
    for t, i in mt.t2m.items():
        if 'ref_name' not in i:
            i['conf'] = round(i['conf'] * run_lnx.SECOND_PASS_SCALE, 3)
            i['method'] = 'hl2ref-' + i['method']
            if i['m'] is not None:
                f = H.funcs[i['m']]
                i['ref_name'] = (f.mangled or '')[1:] or None
                i['ref_dem'] = f.name
    return mt, len(mt.t2m) - n0


def run(mod, secs, xval=True):
    t0 = time.time()
    wp = bmscfg.win(mod)
    W = PEImage(wp)
    W.discover()
    allowed = objanchor.allowed_for(mod)
    hits = objanchor.match(W, secs, allowed=allowed)
    extra = [a for a in hits if a not in W.funcs and W.in_text(a) and not hits[a][3]]
    if extra:
        W.add_starts(extra, 'objmatch')
        hits = objanchor.match(W, secs, allowed=allowed)
    W.prepare()
    M, mp = reference(mod)
    wf = {a: extract(W, f) for a, f in W.funcs.items()}
    mf = feats_of(M, mp, 'elfref')
    t1 = time.time()
    crt = {a: h[0] for a, h in hits.items() if h[1].startswith(('libcmt', 'libcpmt'))}
    mt = Matcher(W, M, wf, mf, crt)
    mt.run(obj_hits=hits)
    mt1, second = mt, 0
    if bmscfg.mac(mod) and os.environ.get('NO_SECOND_PASS') != '1':
        mt, second = second_pass(mod, W, wf, crt, hits, mt1)

    xv = {}
    xbad = []
    if xval:
        mx = Matcher(W, M, wf, mf, crt)
        mx.run(use_vtables=False, obj_hits=hits)
        c = collections.Counter()
        for t, info in mt1.t2m.items():
            if info['method'] in ('vtable', 'vtable-icf') and t in mx.t2m and mx.t2m[t]['m'] is not None:
                o = mx.t2m[t]
                ok = o['m'] == info['m'] or M.funcs[o['m']].name in info['aliases']
                c[(o['method'], ok)] += 1
                if not ok:
                    xbad.append(dict(check='vs-vtable', addr=f'0x{t:08x}', size=W.funcs[t].size, method=o['method'],
                                     vtable=M.funcs[info['m']].name, other=M.funcs[o['m']].name, ev=o['ev']))
        xv['vs_vtable'] = {f'{k[0]}:{"agree" if k[1] else "disagree"}': v for k, v in c.items()}
        mz = Matcher(W, M, wf, mf, crt)
        mz.run(obj_hits={a: h for a, h in hits.items() if a in crt})
        c = collections.Counter()
        for t, info in mt1.t2m.items():
            if info['method'] == 'objmatch' and t in mz.t2m and mz.t2m[t]['m'] is not None:
                ok = M.funcs[mz.t2m[t]['m']].q == M.funcs[info['m']].q
                c[(mz.t2m[t]['method'], ok)] += 1
        xv['vs_exact_obj'] = {f'{k[0]}:{"agree" if k[1] else "disagree"}': v for k, v in c.items()}

    rows = []
    for a in sorted(W.funcs):
        f = W.funcs[a]
        info = mt.t2m.get(a)
        r = dict(address=f'0x{a:08x}', size=f.size, discovered_by=f.how)
        if info:
            r.update(confidence=info['conf'], tier=TIER(info['conf']), method=info['method'], evidence=info['ev'])
            if info['msvc']:
                r['msvc_name'] = info['msvc']
                r['msvc_demangled'] = getattr(mt, 'msvc_dem', {}).get(info['msvc'], info['msvc'])
            nm, dem = out_name(info, M)
            if nm:
                r.update(name=nm, demangled=dem)
            if info['m'] is not None and 'ref_name' not in info:
                r.update(linux_address=f'0x{info["m"]:x}', aliases=info['aliases'])
        rows.append(r)
    out = bmscfg.OUT
    json.dump(rows, open(f'{out}/{mod}.win.json', 'w'), indent=0)
    with open(f'{out}/{mod}.win.csv', 'w', newline='') as fp:
        w = csv.writer(fp)
        w.writerow(['address', 'size', 'name', 'demangled', 'msvc_name', 'confidence', 'method', 'evidence'])
        for r in rows:
            w.writerow([r['address'], r['size'], r.get('name', ''), r.get('demangled', ''), r.get('msvc_name', ''),
                        r.get('confidence', ''), r.get('method', ''), '; '.join(r.get('evidence', []))])
    with open(f'{out}/{mod}.win.map', 'w') as fp, open(f'{out}/{mod}.win.retail.map', 'w') as fr:
        fp.write(f'# {wp}\n# ADDR NAME SIZE CONFIDENCE METHOD EVIDENCE (tab separated; Itanium name of the Linux '
                 f'counterpart, or the MSVC name for CRT/object matches)\n')
        fr.write(f'# {wp}\n# ADDR NAME SIZE  (bytematch --retail-map)\n')
        for r in rows:
            if not r.get('name'):
                continue
            nm = r['name'].replace(' ', '').replace('#', '_')
            ev = '; '.join(r['evidence']).replace('\t', ' ').replace('\n', ' ')
            fp.write(f"{r['address']}\t{nm}\t{r['size']}\t{r['confidence']}\t{r['method']}\t{ev}\n")
            fr.write(f"{r['address']} {nm} {r['size']}\n")

    sz = {a: f.size for a, f in W.funcs.items()}
    crtset = {a for a, i in mt.t2m.items() if i['method'] == 'objmatch-crt'}
    own = [a for a in W.funcs if a not in crtset]
    named = {a for a, i in mt.t2m.items() if out_name(i, M)[0]}
    pct = lambda n, d: round(100 * n / d, 1) if d else 0.0
    ob = sum(sz[a] for a in own)
    tiers = collections.Counter(TIER(mt.t2m[a]['conf']) for a in own if a in named)
    tiers_b = collections.Counter()
    for a in own:
        if a in named:
            tiers_b[TIER(mt.t2m[a]['conf'])] += sz[a]
    ref_named = [a for a, f in M.funcs.items() if f.mangled]
    hit = {i['m'] for i in mt1.t2m.values() if i['m'] is not None}
    stats = dict(module=mod, target=wp, reference=mp, funcs=len(W.funcs), bytes=sum(sz.values()),
                 crt_funcs=len(crtset), crt_bytes=sum(sz[a] for a in crtset), own_funcs=len(own), own_bytes=ob,
                 pct_own_funcs=pct(sum(1 for a in own if a in named), len(own)),
                 pct_own_bytes=pct(sum(sz[a] for a in own if a in named), ob),
                 own_tiers=dict(tiers), own_tier_bytes=dict(tiers_b),
                 pct_own_funcs_by_tier={k: pct(v, len(own)) for k, v in tiers.items()},
                 pct_own_bytes_by_tier={k: pct(v, ob) for k, v in tiers_b.items()},
                 ref_funcs=len(M.funcs), ref_named=len(ref_named),
                 pct_ref_named_found=pct(len(hit & set(ref_named)), len(ref_named)),
                 methods=dict(collections.Counter(i['method'] for i in mt.t2m.values())), second_pass_added=second,
                 matcher_stats=dict(mt.stats), xval=xv, win_vtables=len(W.vtables), ref_vtables=len(M.vtables),
                 discovery=dict(collections.Counter(f.how for f in W.funcs.values())),
                 secs=dict(load_features=round(t1 - t0, 1), total=round(time.time() - t0, 1)))
    json.dump(xbad, open(f'{out}/{mod}.win.xval.json', 'w'), indent=1)
    json.dump(stats, open(f'{out}/{mod}.win.stats.json', 'w'), indent=1)
    return stats


def main(argv):
    mods = bmscfg.ORDER if argv == ['all'] or not argv else argv
    mods = [m for m in mods if bmscfg.MODULES[m][1]]
    secs = obj_sections()
    for m in mods:
        s = run(m, secs, xval=os.environ.get('NO_XVAL') != '1')
        print(json.dumps({k: s[k] for k in ('module', 'funcs', 'crt_funcs', 'own_funcs', 'pct_own_funcs', 'pct_own_bytes',
                                            'own_tiers', 'pct_ref_named_found', 'methods', 'xval', 'secs')}), flush=True)
        print('   ', {k: v for k, v in s['matcher_stats'].items() if k.startswith(('vt-', 'xcheck'))}, flush=True)


if __name__ == '__main__':
    main(sys.argv[1:])
