"""Static-library reference pool.

GNU ld keeps every function of each archive member it pulls in; Apple ld dead-strips. So a Linux
module holds many tier1/mathlib/tier2/... functions that its own macOS dylib lacks. The pool collects
the static-library functions (stabs N_OSO 'libX.a(obj.o)') of every HL2 macOS dylib, deduplicated by
mangled name, with features, at synthetic addresses (image k -> (k+1) << 28)."""
import collections, os, pickle, hashlib
import bmscfg
from macho_img import MachImage, Func
from feats import extract

POOL_IMAGES = ['bin/engine.dylib', 'bin/materialsystem.dylib', 'bin/filesystem_stdio.dylib', 'bin/datacache.dylib',
               'bin/studiorender.dylib', 'bin/vgui2.dylib', 'bin/vguimatsurface.dylib', 'bin/GameUI.dylib',
               'bin/ServerBrowser.dylib', 'bin/shaderapidx9.dylib', 'bin/stdshader_dx9.dylib', 'bin/vphysics.dylib',
               'bin/launcher.dylib', 'bin/inputsystem.dylib', 'bin/soundemittersystem.dylib', 'bin/scenefilecache.dylib',
               'bin/libvstdlib.dylib', 'bin/replay.dylib', 'bin/bsppack.dylib', 'bin/vtex_dll.dylib',
               'hl2/bin/server.dylib', 'hl2/bin/client.dylib', 'hl2mp/bin/server.dylib', 'hl2mp/bin/client.dylib']


def is_static(obj):
    return bool(obj) and '.a(' in obj


def build():
    key = hashlib.sha1(repr([(p, os.path.getsize(f'{bmscfg.MAC_ROOT}/{p}')) for p in POOL_IMAGES]).encode()).hexdigest()[:12]
    cp = os.path.join(bmscfg.CACHE, f'refpool-v2-{key}.pkl')
    if os.path.exists(cp):
        return pickle.load(open(cp, 'rb'))
    funcs, feats, obj_of, src_of = {}, {}, {}, {}
    seen = {}
    for k, rel in enumerate(POOL_IMAGES):
        M = MachImage(f'{bmscfg.MAC_ROOT}/{rel}')
        M.prepare()
        base = (k + 1) << 28
        pick = [a for a, f in M.funcs.items() if f.mangled and is_static(M.obj_of.get(a))]
        local = {}
        for a in pick:
            f = M.funcs[a]
            key2 = (f.mangled, M.obj_of[a]) if not f.glob else (f.mangled, None)
            if key2 in seen:
                local[a] = seen[key2]
                continue
            na = base + a
            seen[key2] = na
            local[a] = na
            g = Func(na, na + f.size, f.mangled, f.name)
            g.q, g.glob, g.aliases = f.q, f.glob, f.aliases
            funcs[na] = g
            obj_of[na] = M.obj_of[a]
            src_of[na] = rel
        for a in pick:
            na = local[a]
            if na in feats or src_of.get(na) != rel or na - base != a:
                continue
            ft = extract(M, M.funcs[a])
            ft.calls = [local[c] for c in ft.calls if c in local]
            ft.frefs = [local[c] for c in ft.frefs if c in local]
            ft.tail = [(t, local[x]) if t == 'func' else (t, x) for t, x in ft.tail if t != 'func' or x in local]
            ft.groups = [(s, tuple(local[c] for c in fr if c in local)) for s, fr in ft.groups]
            ft.groups = [(s, fr) for s, fr in ft.groups if fr]
            feats[na] = ft
        print(f'pool: {rel}: {len(pick)} static-lib funcs, pool now {len(funcs)}', flush=True)
    pool = dict(funcs=funcs, feats=feats, obj_of=obj_of, src_of=src_of)
    os.makedirs(bmscfg.CACHE, exist_ok=True)
    pickle.dump(pool, open(cp, 'wb'))
    return pool


def attach(M, mf, pool):
    """Add pool functions to reference image M (and its feature dict) unless M already has the name."""
    have = {f.mangled for f in M.funcs.values() if f.mangled}
    byname = {f.mangled: a for a, f in M.funcs.items() if f.mangled}
    remap = {}
    for a, f in pool['funcs'].items():
        if f.mangled in have:
            remap[a] = byname[f.mangled]
    added = 0
    for a, f in pool['funcs'].items():
        if a in remap:
            continue
        M.funcs[a] = f
        M.obj_of[a] = pool['obj_of'][a]
        ft = pool['feats'][a]
        if remap:
            ft.calls = [remap.get(c, c) for c in ft.calls]
            ft.frefs = [remap.get(c, c) for c in ft.frefs]
            ft.tail = [(t, remap.get(x, x)) if t == 'func' else (t, x) for t, x in ft.tail]
        mf[a] = ft
        added += 1
    M.pool_src = pool['src_of']
    return added
