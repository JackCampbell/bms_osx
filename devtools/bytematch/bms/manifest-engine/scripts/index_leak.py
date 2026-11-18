#!/usr/bin/env python3
"""Index function definitions in the leak with libclang (i386 Linux target, scout glibc/libstdc++ 4.8).

One translation unit per (source file, define set) taken from projects.json. Definitions keep
their mangled name (Itanium ABI, as GCC emits it), qualified name,
file, line range and flags: t template, s internal linkage, v virtual, i inline (explicit or in-class).

Output: <scratch>/index/<tu-key>.json.gz per TU and <scratch>/index/tus.json (TU key -> file, variant,
parse diagnostics). Needs the `libclang` wheel (scratch venv).

usage: index_leak.py [-j N] [--only SUBSTR]
"""
import argparse, gzip, hashlib, json, os, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed
import cfg
from names import _strip_templates

LIBCLANG = os.environ.get('LIBCLANG', '/opt/homebrew/opt/llvm/lib/libclang.dylib')
RESOURCE_DIR = os.environ.get('CLANG_RESOURCE_DIR', '/opt/homebrew/opt/llvm/lib/clang/23')


def _clang():
    import clang.cindex as ci
    if not ci.Config.loaded and os.path.exists(LIBCLANG):
        ci.Config.set_library_file(LIBCLANG)
    return ci


def _inlined(ci, c):
    import ctypes
    f = ci.conf.lib.clang_Cursor_isFunctionInlined
    if f.restype is not ctypes.c_uint:
        f.argtypes, f.restype = [ci.Cursor], ctypes.c_uint
    return bool(f(c))


def sys_includes():
    s = cfg.SYSROOT
    return ['-isystem', f'{s}/usr/include/c++/4.8',
            '-isystem', f'{s}/usr/include/x86_64-linux-gnu/c++/4.8/32',
            '-isystem', f'{s}/usr/include/c++/4.8/backward',
            '-isystem', f'{s}/usr/include/i386-linux-gnu',
            '-isystem', f'{s}/usr/include']


def tu_args(proj, src):
    is_c = src.endswith('.c')
    args = ['-target', 'i386-pc-linux-gnu', '-resource-dir', RESOURCE_DIR,
            '-nostdinc++', '-nostdlibinc', '-m32', '-march=i686', '-msse',
            '-fno-delayed-template-parsing', '-ferror-limit=0', '-Wno-everything',
            '-fms-extensions' if False else '-fno-ms-extensions']
    args += ['-x', 'c' if is_c else 'c++']
    if not is_c:
        args.append('-std=gnu++11')
    args += [d for d in proj['defines']]
    args += ['-U', 'sprintf', '-U', 'strncpy', '-U', 'PROTECTED_THINGS_ENABLE']
    for inc in proj['includes']:
        args += ['-I', os.path.join(cfg.LEAK, inc)]
    args += sys_includes()
    return args


def tu_key(src, args):
    h = hashlib.sha1(('\0'.join([src] + args)).encode()).hexdigest()[:12]
    return src.replace('/', '__') + '.' + h


def qualname(c):
    parts = []
    p = c
    ci = _clang()
    while p is not None and p.kind != ci.CursorKind.TRANSLATION_UNIT:
        if p.kind in (ci.CursorKind.NAMESPACE,) and not p.spelling:
            parts.append('(anonymous namespace)')
        elif p.spelling:
            parts.append(p.spelling)
        p = p.semantic_parent
    return _strip_templates('::'.join(reversed(parts)))


def index_one(job):
    src, args, key, outdir = job
    ci = _clang()
    t0 = time.time()
    out = os.path.join(outdir, key + '.json.gz')
    idx = ci.Index.create()
    path = os.path.join(cfg.LEAK, src)
    opts = ci.TranslationUnit.PARSE_INCOMPLETE
    try:
        tu = idx.parse(path, args=args, options=opts)
    except Exception as e:
        json.dump(dict(src=src, error=str(e), defs=[]), gzip.open(out, 'wt'))
        return key, src, -1, 0, time.time() - t0
    FK = {ci.CursorKind.FUNCTION_DECL, ci.CursorKind.CXX_METHOD, ci.CursorKind.CONSTRUCTOR,
          ci.CursorKind.DESTRUCTOR, ci.CursorKind.CONVERSION_FUNCTION, ci.CursorKind.FUNCTION_TEMPLATE}
    SCOPES = {ci.CursorKind.NAMESPACE, ci.CursorKind.CLASS_DECL, ci.CursorKind.STRUCT_DECL,
              ci.CursorKind.CLASS_TEMPLATE, ci.CursorKind.UNION_DECL, ci.CursorKind.LINKAGE_SPEC,
              ci.CursorKind.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION, ci.CursorKind.UNEXPOSED_DECL}
    leak = cfg.LEAK.rstrip('/') + '/'
    defs = []
    classes = {}
    seen = set()

    def rel(f):
        if f is None:
            return None
        n = os.path.normpath(f.name)
        return n[len(leak):] if n.startswith(leak) else n

    def in_template(c):
        p = c.semantic_parent
        while p is not None and p.kind != ci.CursorKind.TRANSLATION_UNIT:
            if p.kind in (ci.CursorKind.CLASS_TEMPLATE, ci.CursorKind.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION):
                return True
            p = p.semantic_parent
        return False

    def walk(c):
        for ch in c.get_children():
            k = ch.kind
            if k in FK:
                if ch.is_definition():
                    loc = ch.extent.start
                    f = rel(loc.file)
                    if f is None or f.startswith('/'):
                        continue   # system headers
                    tmpl = k == ci.CursorKind.FUNCTION_TEMPLATE or in_template(ch)
                    try:
                        mg = '' if tmpl else (ch.mangled_name or '')
                    except Exception:
                        mg = ''
                    qn = qualname(ch)
                    sig = (mg, qn, ch.displayname, f, loc.line)
                    if sig in seen:
                        continue
                    seen.add(sig)
                    flags = ''
                    if tmpl:
                        flags += 't'
                    if ch.linkage == ci.LinkageKind.INTERNAL:
                        flags += 's'
                    if k == ci.CursorKind.CXX_METHOD and ch.is_virtual_method():
                        flags += 'v'
                    if _inlined(ci, ch):
                        flags += 'i'
                    defs.append([mg, qn, ch.displayname, f, loc.line, ch.extent.end.line, flags])
                if k == ci.CursorKind.FUNCTION_TEMPLATE or ch.is_definition():
                    pass
            elif k in SCOPES:
                if k in (ci.CursorKind.CLASS_DECL, ci.CursorKind.STRUCT_DECL, ci.CursorKind.CLASS_TEMPLATE) \
                        and ch.is_definition():
                    f = rel(ch.location.file)
                    if f and not f.startswith('/'):
                        classes.setdefault(qualname(ch), [f, ch.location.line])
                walk(ch)

    walk(tu.cursor)
    diags = [d for d in tu.diagnostics if d.severity >= ci.Diagnostic.Error]
    derr = [f'{rel(d.location.file)}:{d.location.line}: {d.spelling}' for d in diags[:30]]
    json.dump(dict(src=src, args=args, ndiag=len(diags), diags=derr, defs=defs, classes=classes),
              gzip.open(out, 'wt'))
    return key, src, len(diags), len(defs), time.time() - t0


def jobs(outdir, only=None):
    pj = json.load(open(os.path.join(cfg.OUT, 'projects.json')))
    projs = []
    for mod, vs in pj['modules'].items():
        for v, p in vs.items():
            projs.append((f'{mod}:{v}', p))
    for lib, vs in pj['libs'].items():
        for v, p in vs.items():
            projs.append((f'lib/{lib}:{v}', p))
    seen = {}
    tus = []
    for tag, p in projs:
        for src in p['files']:
            if not src.endswith(('.cpp', '.c', '.cc', '.cxx')):
                continue
            if only and only not in src:
                continue
            args = tu_args(p, src)
            key = tu_key(src, args)
            tus.append(dict(project=tag, src=src, key=key))
            if key not in seen:
                seen[key] = (src, args, key, outdir)
    return list(seen.values()), tus


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-j', type=int, default=max(1, os.cpu_count() - 2))
    ap.add_argument('--only')
    ap.add_argument('--force', action='store_true')
    a = ap.parse_args()
    outdir = cfg.scratch('index', 'x')[:-2]
    js, tus = jobs(outdir, a.only)
    todo = [j for j in js if a.force or not os.path.exists(os.path.join(outdir, j[2] + '.json.gz'))]
    print(f'{len(js)} unique TUs, {len(todo)} to parse', flush=True)
    with ProcessPoolExecutor(a.j) as ex:
        futs = [ex.submit(index_one, j) for j in todo]
        for n, f in enumerate(as_completed(futs)):
            key, src, nd, nf, dt = f.result()
            if nd or n % 50 == 0:
                print(f'[{n + 1}/{len(todo)}] {src}: {nf} defs, {nd} errors, {dt:.1f}s', flush=True)
    if not a.only:
        json.dump(tus, open(os.path.join(outdir, 'tus.json'), 'w'), indent=0)


if __name__ == '__main__':
    sys.exit(main())
