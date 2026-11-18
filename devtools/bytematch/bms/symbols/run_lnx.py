"""Port names onto stripped Black Mesa Linux modules: python run_lnx.py <module> [...]  (or 'all')

Reference: HL2 Anniversary macOS i386 dylibs (full symbols). Optional exact anchors: scout g++-4.8
objects (gccanchor.py). Outputs to out/<build>/: <mod>.lnx.json/.csv, <mod>.lnx.map (ADDR NAME SIZE
CONFIDENCE METHOD EVIDENCE), <mod>.lnx.retail.map (ADDR NAME SIZE for bytematch --retail-map),
<mod>.lnx.stats.json, <mod>.lnx.xval.json."""
import collections, csv, hashlib, json, os, pickle, re, sys, time
import bmscfg
from elf_img import ELFImage
from macho_img import MachImage
from feats import extract
from lnx_match import LMatcher

THIRD_PARTY = re.compile(
    r'^(_ZN?K?6google8protobuf|EVP_|SSL_|SSL3?_|ssl|tls|dtls|DTLS|TLS|d2i_|i2d_|i2[a-z]|[a-z]2i_|X509|x509|ASN1|asn1|BN_|bn_|'
    r'ENGINE_|engine_|PKCS|pkcs|PEM_|EC_|ec_|ECDSA|ECDH|ecdh|ecdsa|CRYPTO_|crypto_|CMS_|cms_|BIO_|bio_|ERR_|err_|curl_|Curl_|'
    r'UI_|RSA_|rsa_|DSA_|dsa_|DH_|dh_|OBJ_|obj_|OCSP_|ocsp_|CONF_|NCONF_|conf_|RAND_|rand_|HMAC|AES_|aes_|DES_|des_|'
    r'RC2_|RC4|BF_|CAST_|MD4|MD5|SHA|sha|RIPEMD|WHIRLPOOL|CMAC|SRP_|TS_|ts_|OPENSSL|OpenSSL|COMP_|EVP|LHASH|lh_|sk_|'
    r'OBJ|BUF_|v3_|V3_|NETSCAPE|PROXY|POLICY|GENERAL_|DIST_|AUTHORITY|ACCESS_|BASIC_|EXTENDED|ESS_|DIRECTORYSTRING|'
    r'DISPLAYTEXT|NOTICEREF|USERNOTICE|ISSUING|NAME_CONSTRAINTS|SXNET|CRL|EDIPARTY|OTHERNAME|PKEY|pkey_|DSO_|dso_|'
    r'png_|inflate|deflate|crc32|adler32|zlib|zError|zcalloc|zcfree|get_crc_table|compress|uncompress|_tr_|gz|'
    r'lzma_|Lzma|jpeg_|jinit|SDL_|opus_|silk_|celt_|speex_|vorbis_|ogg_|ov_|FT_|FTC_|hb_|idea_|Camellia|camellia|'
    r'SEED_|seed_|CRYPTO|MDC2|private_|fips_|FIPS_|BN|EC|bio|PEM|ERR|curlx_|Curl|ares_|nghttp2_|uv_|'
    # statically linked libgcc unwinder / compiler runtime
    r'uw_|_Unwind_|__gcc_personality|execute_cfa_program|execute_stack_op|extract_cie_info|search_object|'
    r'linear_search_fdes|binary_search_|classify_object_over_fdes|init_object|add_fdes|read_encoded_value|'
    r'base_from_|size_of_encoded_value|__register_frame|__deregister_frame|frame_heapsort|frame_downheap|'
    r'fde_|get_cie_encoding|_Unwind|__frame_state_for|unw_eh_callback|'
    r'__stack_chk_fail_local|__i686\.get_pc_thunk|__x86\.get_pc_thunk)')

# HL2-macOS-reference heuristics are less precise on Black Mesa code than same-build references
# (interfaces and class layouts differ); second-pass confidences are scaled by this factor.
SECOND_PASS_SCALE = 0.8
TIER = lambda c: 'high' if c >= 0.9 else 'medium' if c >= 0.7 else 'low'


def cached(key, fn):
    os.makedirs(bmscfg.CACHE, exist_ok=True)
    p = os.path.join(bmscfg.CACHE, hashlib.sha1(key.encode()).hexdigest()[:16] + '.pkl')
    if os.path.exists(p):
        return pickle.load(open(p, 'rb'))
    v = fn()
    pickle.dump(v, open(p, 'wb'))
    return v


def file_key(path):
    st = os.stat(path)
    return f'{path}:{st.st_size}:{int(st.st_mtime)}'


def feats_of(img, path, tag):
    from feats import Feat
    key = f'feats-v3:{tag}:{file_key(path)}:{len(img.funcs)}'
    return cached(key, lambda: {a: extract(img, f) for a, f in img.funcs.items()})


def third_party(T):
    """Label functions as statically linked third-party code: named by a third-party pattern, or
    lying between two such named functions."""
    named = sorted(a for a, f in T.funcs.items() if f.mangled)
    lab = {a: bool(THIRD_PARTY.match(T.funcs[a].mangled)) for a in named}
    out = set(a for a in named if lab[a])
    import bisect
    for a in T.funcs:
        if a in lab:
            continue
        i = bisect.bisect_left(named, a)
        if 0 < i < len(named) and lab[named[i - 1]] and lab[named[i]]:
            out.add(a)
    return out


class NullRef:
    """Empty reference for modules with no symbolized counterpart (only _srv-pool names and exports)."""
    kind = 'mac'

    def __init__(self):
        self.funcs, self.obj_of, self.vtables, self.typeinfo = {}, {}, [], {}
        self.ti_bases, self.ti_of_cls, self.syms = {}, {}, []

    def ptr_runs(self):
        return []


def rec_name(info, M):
    """Mangled name a matcher record assigns (target-side name first, then the reference's)."""
    if info['msvc'] and info['method'] != 'vtable-derived':
        return info['msvc']
    if info['m'] is not None:
        return ref_mangled(M, info['m'])
    return info['msvc'] or ''


def ref_mangled(M, a):
    """Reference function name as an ELF symbol (Mach-O names carry one extra leading underscore)."""
    mg = M.funcs[a].mangled or ''
    return mg[1:] if M.kind == 'mac' and mg.startswith('_') else mg


def map_name(info, M, dem_cache):
    """(mangled-or-plain name without spaces, demangled) for a matcher record. Target-side names
    (_srv symbols, exports, exact object matches) win over the reference name."""
    nm = info['msvc']
    if nm and not (info['method'] == 'vtable-derived'):
        return nm.replace(' ', ''), dem_cache.get(nm, nm)
    if info['m'] is not None:
        return ref_mangled(M, info['m']), M.funcs[info['m']].name
    m = re.search(r'demangled (.+)$', info['ev'][-1]) if info['ev'] else None
    dem = m.group(1) if m else nm
    return (nm or '').replace(' ', ''), dem


def run(mod, obj_hits_fn=None, xval=True):
    t0 = time.time()
    tp, mp = bmscfg.lnx(mod), bmscfg.mac(mod)
    T = ELFImage(tp)
    T.prepare()
    ref = os.environ.get('REF_' + mod.upper(), bmscfg.ELF_REF.get(mod))
    if ref and ref != 'mac':
        mp = f'{bmscfg.LNX_ROOT}/{ref}'
        M = ELFImage(mp)
        M.prepare()
        M.as_reference()
        mf = feats_of(M, mp, 'elfref')
    elif mp is None:
        M, mf, mp = NullRef(), {}, '(none)'
    else:
        M = MachImage(mp)
        M.prepare()
        mf = feats_of(M, mp, 'mac')
    tf = feats_of(T, tp, 'elf')
    pool_added = 0
    import refpool
    if M.kind == 'mac' and mod != 'tier0' and os.environ.get('NO_POOL') != '1':
        pool_added = refpool.attach(M, mf, refpool.build())
    t1 = time.time()
    hits = obj_hits_fn(T) if obj_hits_fn else {}
    tpset = third_party(T)
    srv = {}
    if os.environ.get('NO_SRV') != '1':
        import srvport
        srv = srvport.srv_anchors(mod, T)

    mt = LMatcher(T, M, tf, mf)
    mt.run_lnx(obj_hits=hits, srv=srv)
    if M.kind == 'elf' and bmscfg.mac(mod) and os.environ.get('NO_SECOND_PASS') != '1':
        # second pass: everything named against the same-build ELF reference seeds a run against the HL2
        # macOS reference, which can reach code the ELF reference lacks (client-side engine)
        from common import demangle_elf
        seeds = {}
        nm = sorted({rec_name(i, M) for i in mt.t2m.values() if rec_name(i, M)})
        dem = dict(zip(nm, demangle_elf(nm)))
        for a, i in mt.t2m.items():
            n = rec_name(i, M)
            if n:
                seeds[a] = (n, dem.get(n, n), i['conf'], i['method'], i['ev'])
        M2 = MachImage(bmscfg.mac(mod))
        M2.prepare()
        mf2 = feats_of(M2, bmscfg.mac(mod), 'mac')
        pool_added = refpool.attach(M2, mf2, refpool.build()) if os.environ.get('NO_POOL') != '1' else 0
        mt2 = LMatcher(T, M2, tf, mf2)
        mt2.run_lnx(srv=seeds)
        for a, i in mt2.t2m.items():
            if a not in seeds:
                i['conf'] = round(i['conf'] * SECOND_PASS_SCALE, 3)
                i['method'] = 'hl2ref-' + i['method']
        M, mf, mt, mp = M2, mf2, mt2, mp + ' + ' + bmscfg.mac(mod)
    xv = {}
    xbad = []
    if srv and os.environ.get('XVAL_SRV', '1') == '1':
        # withhold the _srv names: score every other method against them (ground truth for heuristics)
        ms = LMatcher(T, M, tf, mf)
        ms.run_lnx(obj_hits=hits)
        c = collections.Counter()
        cb = collections.Counter()
        from gccanchor import alias_key
        tiers = collections.Counter()
        for t, (mg, dem, conf, meth, ev) in srv.items():
            if conf < 0.9 or t in tpset:
                continue
            o = ms.t2m.get(t)
            if o is None:
                c[('(unnamed)', None)] += 1
                continue
            got = rec_name(o, M)
            ok = alias_key(got.lstrip('_')) == alias_key(mg.lstrip('_'))
            c[(o['method'], ok)] += 1
            cb[(o['method'], ok)] += T.funcs[t].size
            tiers[f'{TIER(o["conf"])}:{"agree" if ok else "disagree"}'] += 1
            if not ok and len(xbad) < 3000:
                xbad.append(dict(check='vs-srv', addr=f'0x{t:x}', size=T.funcs[t].size, truth=mg, got=got,
                                 method=o['method'], conf=o['conf'], ev=o['ev']))
        lab = lambda k: f'{k[0]}:{"agree" if k[1] else ("disagree" if k[1] is False else "-")}'
        xv['vs_srv'] = {lab(k): v for k, v in c.items()}
        xv['vs_srv_bytes'] = {lab(k): v for k, v in cb.items()}
        xv['vs_srv_by_tier'] = dict(tiers)
    if xval:
        # A: withhold symbol anchors; score against the real symbol names (ground truth)
        ma = LMatcher(T, M, tf, mf)
        ma.run_lnx(obj_hits=hits, use_symbols=False)
        c = collections.Counter()
        for t, info in mt.t2m.items():
            if info['method'] != 'symbol' or info['m'] is None or t in tpset:
                continue
            o = ma.t2m.get(t)
            if o is None:
                c[('(unnamed)', None)] += 1
                continue
            ok = o['m'] == info['m'] or (o['m'] is not None and M.funcs[o['m']].mangled == M.funcs[info['m']].mangled)
            if o['m'] is None:
                ok = (o['msvc'] or '').lstrip('_') == (T.funcs[t].mangled or '').lstrip('_')
            c[(o['method'], ok)] += 1
            if not ok:
                xbad.append(dict(check='vs-symbol', addr=f'0x{t:x}', size=T.funcs[t].size, truth=T.funcs[t].name,
                                 got=M.funcs[o['m']].name if o['m'] is not None else o['msvc'], method=o['method'], ev=o['ev']))
        xv['vs_symbols'] = {f'{k[0]}:{"agree" if k[1] else ("disagree" if k[1] is False else "-")}': v for k, v in c.items()}
        # B: withhold vtables; score against vtable-derived pairs
        mb = LMatcher(T, M, tf, mf)
        mb.run_lnx(obj_hits=hits, use_vtables=False)
        c = collections.Counter()
        for t, info in mt.t2m.items():
            if info['method'] != 'vtable' or info['m'] is None:
                continue
            o = mb.t2m.get(t)
            if o is None or o['m'] is None:
                continue
            ok = o['m'] == info['m']
            c[(o['method'], ok)] += 1
            if not ok:
                xbad.append(dict(check='vs-vtable', addr=f'0x{t:x}', size=T.funcs[t].size, vtable=M.funcs[info['m']].name,
                                 got=M.funcs[o['m']].name, method=o['method'], ev=o['ev'] + info['ev']))
        xv['vs_vtable'] = {f'{k[0]}:{"agree" if k[1] else "disagree"}': v for k, v in c.items()}
        if hits:
            mc = LMatcher(T, M, tf, mf)
            mc.run_lnx(obj_hits=None)
            c = collections.Counter()
            for t, info in mt.t2m.items():
                if not info['method'].startswith('objmatch') or info['m'] is None:
                    continue
                o = mc.t2m.get(t)
                if o is None or o['m'] is None:
                    continue
                ok = M.funcs[o['m']].mangled == M.funcs[info['m']].mangled
                c[(o['method'], ok)] += 1
                if not ok:
                    xbad.append(dict(check='vs-objmatch', addr=f'0x{t:x}', size=T.funcs[t].size,
                                     exact=M.funcs[info['m']].name, got=M.funcs[o['m']].name, method=o['method'], ev=o['ev']))
            xv['vs_objmatch'] = {f'{k[0]}:{"agree" if k[1] else "disagree"}': v for k, v in c.items()}

    from common import demangle_elf
    tn = sorted({i['msvc'] for i in mt.t2m.values() if i['msvc']})
    dem_cache = dict(zip(tn, demangle_elf(tn)))
    rows = []
    for a in sorted(T.funcs):
        f = T.funcs[a]
        info = mt.t2m.get(a)
        r = dict(address=f'0x{a:08x}', size=f.size, discovered_by=f.how, third_party=a in tpset)
        if info:
            mg, dem = map_name(info, M, dem_cache)
            r.update(name=mg, demangled=dem, confidence=info['conf'], tier=TIER(info['conf']), method=info['method'],
                     evidence=info['ev'])
            if info['m'] is not None:
                r.update(mac_address=f'0x{info["m"]:x}', mac_obj=M.obj_of.get(info['m']), aliases=info['aliases'],
                         mac_image=getattr(M, 'pool_src', {}).get(info['m'], os.path.relpath(mp, os.path.dirname(os.path.dirname(mp)))))
        rows.append(r)
    out = bmscfg.OUT
    os.makedirs(out, exist_ok=True)
    json.dump(rows, open(f'{out}/{mod}.lnx.json', 'w'), indent=0)
    with open(f'{out}/{mod}.lnx.csv', 'w', newline='') as fp:
        w = csv.writer(fp)
        w.writerow(['address', 'size', 'name', 'demangled', 'confidence', 'method', 'third_party', 'mac_obj', 'evidence'])
        for r in rows:
            w.writerow([r['address'], r['size'], r.get('name', ''), r.get('demangled', ''), r.get('confidence', ''),
                        r.get('method', ''), int(r['third_party']), r.get('mac_obj', ''), '; '.join(r.get('evidence', []))])
    with open(f'{out}/{mod}.lnx.map', 'w') as fp, open(f'{out}/{mod}.lnx.retail.map', 'w') as fr:
        fp.write(f'# {tp}\n# ADDR NAME SIZE CONFIDENCE METHOD EVIDENCE (tab separated)\n')
        fr.write(f'# {tp}\n# ADDR NAME SIZE  (bytematch --retail-map)\n')
        seen = collections.Counter(r['name'] for r in rows if r.get('name'))
        for r in rows:
            if not r.get('name'):
                continue
            nm = r['name'].replace('#', '_')
            ev = '; '.join(r['evidence']).replace('\t', ' ').replace('\n', ' ')
            fp.write(f"{r['address']}\t{nm}\t{r['size']}\t{r['confidence']}\t{r['method']}\t{ev}\n")
            fr.write(f"{r['address']} {nm} {r['size']}\n")

    sz = {a: f.size for a, f in T.funcs.items()}
    own = [a for a in T.funcs if a not in tpset]
    named = set(mt.t2m)
    pct = lambda n, d: round(100 * n / d, 1) if d else 0.0
    tiers = collections.Counter(TIER(mt.t2m[a]['conf']) for a in own if a in named)
    tiers_b = collections.Counter()
    for a in own:
        if a in named:
            tiers_b[TIER(mt.t2m[a]['conf'])] += sz[a]
    ob = sum(sz[a] for a in own)
    mac_hit = {i['m'] for i in mt.t2m.values() if i['m'] is not None}
    mac_b = sum(f.size for f in M.funcs.values())
    stats = dict(
        module=mod, target=tp, reference=mp, funcs=len(T.funcs), bytes=sum(sz.values()),
        text_bytes=T.text['size'],
        thirdparty_funcs=len(tpset), thirdparty_bytes=sum(sz[a] for a in tpset),
        own_funcs=len(own), own_bytes=ob,
        own_named_funcs=sum(1 for a in own if a in named), own_named_bytes=sum(sz[a] for a in own if a in named),
        pct_own_funcs=pct(sum(1 for a in own if a in named), len(own)),
        pct_own_bytes=pct(sum(sz[a] for a in own if a in named), ob),
        own_tiers=dict(tiers), own_tier_bytes=dict(tiers_b),
        pct_own_funcs_by_tier={k: pct(v, len(own)) for k, v in tiers.items()},
        pct_own_bytes_by_tier={k: pct(v, ob) for k, v in tiers_b.items()},
        pct_own_bytes_ref_named=pct(sum(sz[a] for a in own if a in named and mt.t2m[a]['m'] is not None), ob),
        ref_funcs=len(M.funcs), ref_funcs_found=len(mac_hit), pct_ref_funcs_found=pct(len(mac_hit), len(M.funcs)),
        pct_ref_bytes_found=pct(sum(M.funcs[m].size for m in mac_hit), mac_b),
        methods=dict(collections.Counter(i['method'] for a, i in mt.t2m.items() if a not in tpset)),
        method_bytes=dict(sum((collections.Counter({i['method']: sz[a]}) for a, i in mt.t2m.items() if a not in tpset),
                              collections.Counter())),
        matcher_stats=dict(mt.stats), xval=xv,
        target_vtables=len(T.vtables), target_typeinfo=len(T.typeinfo), ref_vtables=len(M.vtables),
        discovery=dict(collections.Counter(f.how for f in T.funcs.values())),
        obj_hits=len(hits), ref_pool_funcs=pool_added,
        secs=dict(load_features=round(t1 - t0, 1), total=round(time.time() - t0, 1)))
    json.dump(xbad, open(f'{out}/{mod}.lnx.xval.json', 'w'), indent=1)
    json.dump(stats, open(f'{out}/{mod}.lnx.stats.json', 'w'), indent=1)
    if os.environ.get('NO_CALIB') != '1':
        import calib
        calib.apply(mod, calib.precision_table())
        stats = json.load(open(f'{out}/{mod}.lnx.stats.json'))
    return stats


def main(argv):
    mods = bmscfg.ORDER if argv == ['all'] or not argv else argv
    hits_fn = None
    if os.environ.get('NO_OBJ') != '1':
        try:
            import gccanchor
            hits_fn = gccanchor.hits_for
        except ImportError:
            pass
    for m in mods:
        s = run(m, (lambda T, m=m: hits_fn(T, m)) if hits_fn else None, xval=os.environ.get('NO_XVAL') != '1')
        print(json.dumps({k: s[k] for k in ('module', 'funcs', 'thirdparty_funcs', 'own_funcs', 'pct_own_funcs',
                                            'pct_own_bytes', 'own_tiers', 'pct_ref_funcs_found', 'methods', 'xval',
                                            'obj_hits', 'secs')}), flush=True)
        print('   ', {k: v for k, v in s['matcher_stats'].items() if k.startswith(('vt-', 'xcheck', 'obj'))}, flush=True)


if __name__ == '__main__':
    main(sys.argv[1:])
