"""Names from the unstripped Linux dedicated-server (_srv) modules of the same build.

1. export: every _srv .symtab function as a map (ADDR NAME SIZE).
2. twin port: stripped module vs its _srv twin. Functions are hashed by a layout-independent normalized
   instruction stream (alignment nops dropped, internal branches as instruction indices, calls as 'X',
   PIC/GOT-relative displacements and large immediates masked). Address-ordered hash sequences are
   aligned (difflib); equal runs pair exactly, equal-length gaps pair in order when sizes agree.
3. pool: any stripped module vs all _srv modules: unique normalized hash on both sides.

usage: python srvport.py export|twins|pool [module ...]"""
import collections, difflib, hashlib, json, os, sys
import bmscfg
from elf_img import ELFImage
from gccanchor import canon

SRV = {   # stripped module -> _srv twin (same depot dir)
    'tier0': 'bin/libtier0_srv.so', 'vstdlib': 'bin/libvstdlib_srv.so', 'scenefilecache': 'bin/scenefilecache_srv.so',
    'soundemittersystem': 'bin/soundemittersystem_srv.so', 'datacache': 'bin/datacache_srv.so',
    'studiorender': 'bin/studiorender_srv.so', 'materialsystem': 'bin/materialsystem_srv.so',
    'engine': 'bin/engine_srv.so', 'server': 'bms/bin/server_srv.so',
    'vphysics': 'bin/vphysics_srv.so', 'replay': 'bin/replay_srv.so', 'dedicated': 'bin/dedicated_srv.so',
    'shaderapiempty': 'bin/shaderapiempty_srv.so',
}
EXTRA_SRV = []
ALL_SRV = sorted(set(SRV.values()) | set(EXTRA_SRV))
MIN_INSNS_POOL = 8


def srv_path(rel):
    return f'{bmscfg.LNX_ROOT}/{rel}'


def linked_key(img, f):
    """Hash of the normalized stream with layout-dependent values masked."""
    code = img.read(f.start, f.size)
    c = canon(code) if code else None
    if not c:
        return None, 0
    out = []
    for shp, vals in c:
        if vals is None:
            out.append((shp,))
            continue
        v2 = []
        k = 0
        for s in shp[1:]:
            if s == 'I' or (isinstance(s, tuple) and s[0] == 'M'):
                v = vals[k]; k += 1
                sv = v - (1 << 32) if v & 0x80000000 else v
                if isinstance(s, tuple) and s[2] not in (0,) and s[2] not in _SP_REGS and abs(sv) >= 0x1000:
                    v = None   # GOT-relative (PIC base register + large offset)
                elif isinstance(s, tuple) and s[2] == 0:
                    v = None   # absolute address
                elif s == 'I' and abs(sv) >= 0x10000:
                    v = None
                v2.append(v)
        out.append((shp, tuple(v2)))
    return hashlib.sha1(repr(out).encode()).hexdigest()[:20], len(c)


_SP_REGS = set()


def _init_regs():
    from capstone import x86 as X
    _SP_REGS.update({X.X86_REG_ESP, X.X86_REG_EBP})


def keys_of(img, path):
    import run_lnx
    def mk():
        _init_regs()
        return {a: linked_key(img, f) for a, f in img.funcs.items()}
    if not _SP_REGS:
        _init_regs()
    return run_lnx.cached(f'linkedkeys-v2:{run_lnx.file_key(path)}:{len(img.funcs)}', mk)


def load(path):
    img = ELFImage(path)
    return img, keys_of(img, path)


def symnames(img):
    """addr -> (mangled, demangled) from the unstripped image (shortest name at an address)."""
    return {a: (f.mangled, f.name) for a, f in img.funcs.items() if f.mangled}


def export(rel):
    path = srv_path(rel)
    img = ELFImage(path)
    os.makedirs(f'{bmscfg.OUT}/srv', exist_ok=True)
    base = os.path.basename(rel)[:-3]
    n = 0
    with open(f'{bmscfg.OUT}/srv/{base}.map', 'w') as fp, open(f'{bmscfg.OUT}/srv/{base}.full.map', 'w') as ff:
        fp.write(f'# {path}\n# ADDR NAME SIZE  (from .symtab; bytematch --retail-map)\n')
        ff.write(f'# {path}\n# ADDR NAME SIZE DEMANGLED ALIASES (tab separated)\n')
        for a in sorted(img.funcs):
            f = img.funcs[a]
            if not f.mangled:
                continue
            fp.write(f'0x{a:08x} {f.mangled} {f.size}\n')
            ff.write(f'0x{a:08x}\t{f.mangled}\t{f.size}\t{f.name}\t{"; ".join(f.aliases)}\n')
            n += 1
    unnamed = sum(1 for f in img.funcs.values() if not f.mangled)
    return dict(module=base, funcs=len(img.funcs), named=n, unnamed=unnamed,
                named_bytes=sum(f.size for f in img.funcs.values() if f.mangled),
                bytes=sum(f.size for f in img.funcs.values()))


def twin_port(T, tk, S, sk):
    """-> {target addr: (srv addr, conf, method, evidence)}"""
    ta, sa = sorted(T.funcs), sorted(S.funcs)
    a_keys = [tk[a][0] or f'none{a}' for a in ta]
    b_keys = [sk[a][0] or f'none-s{a}' for a in sa]
    sm = difflib.SequenceMatcher(None, a_keys, b_keys, autojunk=False)
    out = {}
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == 'equal':
            for i, j in zip(range(i1, i2), range(j1, j2)):
                if tk[ta[i]][0] is None:
                    sz_ok = T.funcs[ta[i]].size == S.funcs[sa[j]].size
                    if sz_ok:
                        out[ta[i]] = (sa[j], 0.9, 'srv-twin-order', ['undecodable function, same size and position'])
                    continue
                out[ta[i]] = (sa[j], 0.99, 'srv-twin', [f'same normalized code as {os.path.basename(S.path)} 0x{sa[j]:x}'])
        elif op == 'replace' and i2 - i1 == j2 - j1:
            for i, j in zip(range(i1, i2), range(j1, j2)):
                x, y = T.funcs[ta[i]].size, S.funcs[sa[j]].size
                if min(x, y) / max(x, y, 1) >= 0.8:
                    out[ta[i]] = (sa[j], 0.85 if x == y else 0.75, 'srv-twin-order',
                                  [f'aligned gap position (code differs), size {x} vs {y}'])
    return out


_POOL = None


def pool():
    """normalized key -> set of (rel, addr, mangled) over all _srv modules (named functions only)."""
    global _POOL
    if _POOL is None:
        idx = collections.defaultdict(list)
        names = {}
        for rel in ALL_SRV:
            S, sk = load(srv_path(rel))
            for a, (k, n) in sk.items():
                f = S.funcs[a]
                if k and n >= MIN_INSNS_POOL and f.mangled:
                    idx[k].append((rel, a, f.mangled, f.name))
        _POOL = idx
    return _POOL


def pool_port(T, tk, skip=()):
    p = pool()
    cnt = collections.Counter(k for k, n in tk.values() if k)
    out = {}
    for a, (k, n) in tk.items():
        if a in skip or not k or n < MIN_INSNS_POOL or cnt[k] != 1 or k not in p:
            continue
        ents = p[k]
        names = {e[2] for e in ents}
        if len(names) != 1:
            continue
        rel, sa, mg, dem = ents[0]
        out[a] = (mg, dem, 0.95 if len(ents) == 1 else 0.93, 'srv-pool',
                  [f'same normalized code as {os.path.basename(rel)} 0x{sa:x}' + (f' (+{len(ents) - 1} identical copies)' if len(ents) > 1 else '')])
    return out


def srv_anchors(mod, T):
    """{target addr: (mangled, demangled, conf, method, evidence)} from twin + pool."""
    import run_lnx
    tk = keys_of(T, T.path)
    res = {}
    if mod in SRV:
        S, sk = load(srv_path(SRV[mod]))
        for a, (sa, conf, meth, ev) in twin_port(T, tk, S, sk).items():
            f = S.funcs[sa]
            if f.mangled:
                res[a] = (f.mangled, f.name, conf, meth, ev)
    for a, v in pool_port(T, tk, skip=res).items():
        res[a] = v
    return res


def main(argv):
    cmd, mods = argv[0], argv[1:]
    if cmd == 'export':
        st = [export(rel) for rel in ALL_SRV]
        json.dump(st, open(f'{bmscfg.OUT}/srv/export_stats.json', 'w'), indent=1)
        for s in st:
            print(s)
    elif cmd in ('twins', 'pool'):
        for m in mods or bmscfg.ORDER:
            T = ELFImage(bmscfg.lnx(m))
            r = srv_anchors(m, T) if cmd == 'twins' else {a: v for a, v in pool_port(T, keys_of(T, T.path)).items()}
            c = collections.Counter(v[3] for v in r.values())
            tb = sum(f.size for f in T.funcs.values())
            nb = sum(T.funcs[a].size for a in r)
            print(m, len(T.funcs), 'named', len(r), f'{100 * len(r) / len(T.funcs):.1f}% funcs {100 * nb / tb:.1f}% bytes', dict(c), flush=True)


if __name__ == '__main__':
    main(sys.argv[1:])
