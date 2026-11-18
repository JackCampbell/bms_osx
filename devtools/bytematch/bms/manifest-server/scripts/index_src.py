#!/usr/bin/env python3
"""Index every function definition of a source tree with libclang (i386 Linux target, scout sysroot).

Each .cpp is parsed as the server would compile it (VPC defines and include dirs of SDK 2013 MP's
server_hl2mp makefile; game-specific defines added by directory).
Every function/method/ctor/dtor *definition* reached from the TU is recorded once per (USR, file):
mangled name (Itanium, as clang mangles for i386-linux), qualified name, file, line, whether it is in
the main file, static linkage, template-ness. Class definitions are recorded too.

usage: index_src.py <tree-name> <root> <list-file|-> <out.jsonl> [-j N]
  list-file: .cpp paths relative to root (one per line); '-' = default set for the tree
Output: one JSON object per TU: {tu, ok, diags, defs:[...], classes:[...]}"""
import json, os, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed
import cfg

SYSROOT = f'{cfg.WORK}/sysroot'
RESOURCE = '/opt/homebrew/opt/llvm/lib/clang/23'

BASE_DEFINES = ('VPC RAD_TELEMETRY_DISABLED NDEBUG GNUC POSIX COMPILER_GCC _DLL_EXT=.so _LINUX LINUX _POSIX '
                'GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL VERSION_SAFE_STEAM_API_INTERFACES '
                'PROTECTED_THINGS_ENABLE SOURCE1=1 VPROF_LEVEL=1 NO_HOOK_MALLOC NO_MALLOC_OVERRIDE _EXTERNAL_DLL_EXT=.so').split()
SERVER_DEFINES = ('DLLNAME=server BINK_VIDEO DEV_BUILD FRAME_POINTER_OMISSION_DISABLED GAME_DLL VECTOR SWDS '
                  'USE_NAV_MESH HL2MP HL2_DLL VPCGAMECAPS=HL2MP VPCGAME=hl2mp').split()
SERVER_INCS = ('common public public/tier0 public/tier1 thirdparty/SDL2 game/server/generated_proto_mod_hl2mp '
               'thirdparty/protobuf-2.3.0/src game/server game/shared utils/common game/shared/econ '
               'game/server/NextBot game/shared/hl2 game/server/hl2 game/server/hl2mp game/shared/hl2mp').split()
LIB_INCS = 'common public public/tier0 public/tier1 public/tier2 public/tier3'.split()

# directory -> extra defines / include dirs (relative to root)
DIR_EXTRA = {
    'episodic': (['HL2_EPISODIC'], ['game/server/episodic', 'game/shared/episodic']),
    'hl1': (['HL1_DLL'], ['game/server/hl1', 'game/shared/hl1']),
}
SKIP_GAME_DIRS = {'tf', 'tf2', 'tfc', 'dod', 'cstrike', 'portal', 'xbox', 'NavUI', 'econ', 'sixense', 'workshop'}


def default_list(tree, root):
    out = []
    if tree == 'sdk':
        dirs = ['game/server', 'game/shared', 'public', 'tier1', 'mathlib', 'common']
    else:   # leak: libraries the SDK only ships prebuilt, plus game code for files the SDK lacks
        dirs = ['game/server', 'game/shared', 'tier2', 'tier3', 'particles', 'dmxloader', 'bitmap', 'raytrace',
                'vtf', 'choreoobjects', 'public', 'tier1', 'mathlib', 'common']
    for d in dirs:
        for dp, dn, fn in os.walk(os.path.join(root, d)):
            rel = os.path.relpath(dp, root)
            parts = rel.split(os.sep)
            if parts[0] == 'game' and len(parts) > 2 and parts[2] in SKIP_GAME_DIRS:
                dn[:] = []
                continue
            dn[:] = [x for x in dn if not (parts[0] == 'game' and len(parts) == 2 and x in SKIP_GAME_DIRS)]
            for f in sorted(fn):
                if f.endswith('.cpp'):
                    out.append(os.path.join(rel, f))
    return out


def args_for(root, rel):
    parts = rel.split('/')
    game = parts[0] == 'game' or (parts[0] == 'public' and len(parts) == 2) or parts[0] in ('common', 'tier1', 'mathlib')
    defs = BASE_DEFINES + (SERVER_DEFINES if game else [])
    incs = SERVER_INCS if game else LIB_INCS + [parts[0]]
    for p in parts[:-1]:
        if p in DIR_EXTRA:
            d, i = DIR_EXTRA[p]
            defs = defs + d
            incs = incs + i
    a = ['-x', 'c++', '-std=gnu++11', '-target', 'i386-pc-linux-gnu', '-nostdinc', '-fsyntax-only',
         '-Wno-everything', '-ferror-limit=0', '-fno-delayed-template-parsing',
         '-isystem', f'{RESOURCE}/include',
         '-isystem', f'{SYSROOT}/usr/include/c++/4.8',
         '-isystem', f'{SYSROOT}/usr/include/x86_64-linux-gnu/c++/4.8/32',
         '-isystem', f'{SYSROOT}/usr/include/c++/4.8/backward',
         '-isystem', f'{SYSROOT}/usr/include/i386-linux-gnu',
         '-isystem', f'{SYSROOT}/usr/include']
    a += [f'-D{d}' for d in defs]
    a += [f'-I{os.path.join(root, i)}' for i in incs]
    return a


_ci = None


def ci():
    global _ci
    if _ci is None:
        import clang.cindex as c
        if not c.Config.loaded:
            c.Config.set_library_file(f'{cfg.LLVM}/lib/libclang.dylib')
        _ci = c
    return _ci


FUNC_KINDS = ('FUNCTION_DECL', 'CXX_METHOD', 'CONSTRUCTOR', 'DESTRUCTOR', 'CONVERSION_FUNCTION', 'FUNCTION_TEMPLATE')
SCOPE_KINDS = ('NAMESPACE', 'LINKAGE_SPEC', 'UNEXPOSED_DECL', 'CLASS_DECL', 'STRUCT_DECL', 'UNION_DECL',
               'CLASS_TEMPLATE', 'CLASS_TEMPLATE_PARTIAL_SPECIALIZATION')
CLASS_KINDS = ('CLASS_DECL', 'STRUCT_DECL', 'UNION_DECL', 'CLASS_TEMPLATE', 'CLASS_TEMPLATE_PARTIAL_SPECIALIZATION')


def qual(cur):
    parts = []
    c = cur.semantic_parent
    while c is not None and c.kind.name != 'TRANSLATION_UNIT':
        if c.kind.name in ('NAMESPACE',) or c.kind.name in CLASS_KINDS:
            parts.append(c.spelling or '(anonymous)')
        c = c.semantic_parent
    return '::'.join(reversed(parts))


def parse_one(job):
    root, rel = job
    c = ci()
    t0 = time.time()
    idx = c.Index.create()
    path = os.path.join(root, rel)
    # bodies are parsed: with PARSE_SKIP_FUNCTION_BODIES libclang no longer reports definitions
    opts = c.TranslationUnit.PARSE_INCOMPLETE
    try:
        tu = idx.parse(path, args=args_for(root, rel), options=opts)
    except Exception as e:  # noqa: BLE001
        return dict(tu=rel, ok=False, err=str(e), defs=[], classes=[])
    errs = [str(d) for d in tu.diagnostics if d.severity >= 3]
    rootp = root.rstrip('/') + '/'
    defs, classes, seen = [], [], set()
    K = c.CursorKind

    def relf(f):
        n = f.name
        return n[len(rootp):] if n.startswith(rootp) else None   # None: system header

    def walk(cur, depth):
        for ch in cur.get_children():
            loc = ch.location
            if loc.file is None:
                continue
            fr = relf(loc.file)
            if fr is None:
                continue
            k = ch.kind.name
            if k in FUNC_KINDS:
                if not ch.is_definition():
                    continue
                usr = ch.get_usr()
                key = (usr, fr)
                if key in seen:
                    continue
                seen.add(key)
                tmpl = k == 'FUNCTION_TEMPLATE' or ch.semantic_parent.kind.name in ('CLASS_TEMPLATE', 'CLASS_TEMPLATE_PARTIAL_SPECIALIZATION')
                mg = None
                if not tmpl:
                    try:
                        mg = ch.mangled_name or None
                    except Exception:  # noqa: BLE001
                        mg = None
                lex = ch.lexical_parent
                defs.append(dict(k=k[:4], n=ch.spelling, q=qual(ch), m=mg, f=fr, l=loc.line,
                                 st=ch.storage_class.name == 'STATIC' and ch.semantic_parent.kind.name not in CLASS_KINDS,
                                 t=tmpl, inl=lex is not None and lex.kind.name in CLASS_KINDS,
                                 dn=ch.displayname, usr=usr))
            elif k in SCOPE_KINDS:
                if k in CLASS_KINDS and ch.is_definition():
                    q = qual(ch)
                    nm = (q + '::' if q else '') + (ch.spelling or '(anonymous)')
                    key = ('C' + nm, fr)
                    if key not in seen:
                        seen.add(key)
                        bases = [b.type.spelling for b in ch.get_children() if b.kind == K.CXX_BASE_SPECIFIER]
                        classes.append(dict(n=nm, f=fr, l=loc.line, b=bases))
                walk(ch, depth + 1)

    walk(tu.cursor, 0)
    return dict(tu=rel, ok=True, nerr=len(errs), diags=errs[:20], defs=defs, classes=classes,
                secs=round(time.time() - t0, 2))


def main(argv):
    tree, root, lst, out = argv[:4]
    jobs = int(argv[argv.index('-j') + 1]) if '-j' in argv else os.cpu_count()
    files = default_list(tree, root) if lst == '-' else [l.strip() for l in open(lst) if l.strip()]
    done = set()
    if os.path.exists(out):
        for line in open(out):
            try:
                done.add(json.loads(line)['tu'])
            except Exception:  # noqa: BLE001
                pass
    todo = [f for f in files if f not in done]
    print(f'{tree}: {len(files)} TUs, {len(todo)} to parse with {jobs} workers', flush=True)
    t0 = time.time()
    seen = set()   # header definitions are written once, by the first TU that reaches them
    if os.path.exists(out):
        for line in open(out):
            r = json.loads(line)
            seen.update((d['usr'], d['f']) for d in r['defs'] if d['f'] != r['tu'])
            seen.update(('C' + d['n'], d['f']) for d in r['classes'] if d['f'] != r['tu'])
    with open(out, 'a') as fp, ProcessPoolExecutor(jobs) as ex:
        futs = {ex.submit(parse_one, (root, f)): f for f in todo}
        for n, fu in enumerate(as_completed(futs), 1):
            try:
                r = fu.result()
            except Exception as e:  # noqa: BLE001
                r = dict(tu=futs[fu], ok=False, err=repr(e), defs=[], classes=[])
            tu = r['tu']
            r['defs'] = [d for d in r['defs'] if d['f'] == tu or (d['usr'], d['f']) not in seen]
            seen.update((d['usr'], d['f']) for d in r['defs'] if d['f'] != tu)
            r['classes'] = [d for d in r['classes'] if d['f'] == tu or ('C' + d['n'], d['f']) not in seen]
            seen.update(('C' + d['n'], d['f']) for d in r['classes'] if d['f'] != tu)
            fp.write(json.dumps(r) + '\n')
            if n % 50 == 0:
                fp.flush()
                print(f'  {n}/{len(todo)} {time.time() - t0:.0f}s', flush=True)
    print('done', time.time() - t0)


if __name__ == '__main__':
    main(sys.argv[1:])
