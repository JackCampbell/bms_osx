"""Compiled references: our scout g++-4.8 (recipe r3) objects of a module, linked unstripped.

The link keeps .symtab, the relocations (--emit-relocs) and a link map, so the result serves both as
an exact-byte pattern source (crefanchor.py) and as an ELF reference for the matcher (call graph,
vtables, strings, object of every function). Undefined symbols are allowed: third-party archives,
import libraries and TUs that failed to compile are simply missing.

usage: python cref.py snapshot <module> ...   copy obj_<var>/*.o + makefiles from CREF_SRC
       python cref.py link <module> ...       archives + link in the scout image
       python cref.py status
Env: CREF_SRC (tree with <projdir>/obj_<var>/, default this checkout), CREF_VAR (default r3),
     IMAGE (scout SDK image). Output: $WORK/cref/<var>/{src,lib,<module>.so,<module>.so.map}."""
import json, os, re, shutil, subprocess, sys, time
import bmscfg

VAR = os.environ.get('CREF_VAR', 'r3')
SRC = os.environ.get('CREF_SRC', os.path.abspath(os.path.join(bmscfg.HERE, '../../../..')))
IMAGE = os.environ.get('IMAGE', 'registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0')
ROOT = os.path.join(bmscfg.WORK, 'cref', VAR)
SNAP = os.path.join(ROOT, 'src')
# Archives a makefile names differently from the project that builds them.
ALIASES = {'libjpeg.a': 'jpeglib.a'}


def path(mod):
    return os.path.join(ROOT, f'{mod}.so')


def available(mod):
    return mod in bmscfg.CREF and os.path.exists(path(mod))


def _block(text, var):
    m = re.search(r'^%s\s*=\s*\\\n(.*?)(?:\n\s*\n|\Z)' % re.escape(var), text, re.M | re.S)
    if not m:
        return []
    return [l.strip().rstrip('\\').strip() for l in m.group(1).splitlines() if l.strip().rstrip('\\').strip()]


def _var(text, name):
    m = re.search(r'^%s=(.*)$' % re.escape(name), text, re.M)
    return m.group(1).strip() if m else ''


def parse(root, projdir, mak):
    text = open(os.path.join(root, projdir, mak), errors='replace').read()
    objs = re.findall(r'^\$\(OBJ_DIR\)/(\S+\.o) : ', text, re.M)
    libs = []
    for item in _block(text, 'LIBFILES'):
        libs += [x for x in item.split() if x.endswith('.a')]
    return dict(projdir=projdir, makefile=mak, conftype=_var(text, 'CONFTYPE'), output=_var(text, 'OUTPUTFILE'),
                objs=objs, libs=libs)


def lib_projects(root):
    """archive basename -> (projdir, makefile) for every client-config static library makefile."""
    out = {}
    for dp, dn, fn in os.walk(root):
        dn[:] = [d for d in dn if not d.startswith(('obj_', '.git')) and d not in ('lib', 'thirdparty', 'external')]
        for f in fn:
            if f.endswith('_linux32.mak'):
                text = open(os.path.join(dp, f), errors='replace').read(4096)
                if _var(text, 'CONFTYPE') == 'lib':
                    out.setdefault(os.path.basename(_var(text, 'OUTPUTFILE')), (os.path.relpath(dp, root), f))
    return out


def closure(root, mod, libidx):
    """Module project plus the static-library projects it links, as parsed makefiles.
    A '@libs' entry names no project: the archives listed in its second field, linked whole."""
    projdir, mak = bmscfg.CREF[mod]
    if projdir == '@libs':
        return None, [(b, parse(root, *libidx[b])) for b in mak.split() if b in libidx]
    p = parse(root, projdir, mak)
    libs, seen = [], set()
    for item in p['libs']:
        b = os.path.basename(item)
        b = ALIASES.get(b, b)
        if b in seen or b not in libidx:
            continue
        seen.add(b)
        libs.append((b, parse(root, *libidx[b])))
    return p, libs


def snapshot(mods):
    libidx = lib_projects(SRC)
    rev = subprocess.run(['git', '-C', SRC, 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
    dirty = subprocess.run(['git', '-C', SRC, 'status', '--short', '-uno'], capture_output=True, text=True).stdout
    for mod in mods:
        p, libs = closure(SRC, mod, libidx)
        for q in ([p] if p else []) + [l for _, l in libs]:
            src_obj = os.path.join(SRC, q['projdir'], f'obj_{VAR}')
            dst = os.path.join(SNAP, q['projdir'])
            os.makedirs(os.path.join(dst, f'obj_{VAR}'), exist_ok=True)
            shutil.copy2(os.path.join(SRC, q['projdir'], q['makefile']), dst)
            have = 0
            for o in q['objs']:
                s = os.path.join(src_obj, o)
                if os.path.exists(s):
                    shutil.copy2(s, os.path.join(dst, f'obj_{VAR}', o))
                    have += 1
            print(f'{mod}: {q["projdir"]}/{q["makefile"]}: {have}/{len(q["objs"])} objects', flush=True)
    with open(os.path.join(ROOT, 'SNAPSHOT.txt'), 'a') as fp:
        fp.write(f'{time.strftime("%Y-%m-%d %H:%M")} {" ".join(mods)} from {SRC} @ {rev}\n')
        if dirty:
            fp.write('  uncommitted: ' + ' '.join(l.split()[-1] for l in dirty.splitlines()) + '\n')


def link_script(mod, libidx):
    p, libs = closure(SNAP, mod, libidx)
    sh = ['set -e']
    archives = []
    for b, q in libs:
        objs = [f'/work/src/{q["projdir"]}/obj_{VAR}/{o}' for o in q['objs']
                if os.path.exists(os.path.join(SNAP, q['projdir'], f'obj_{VAR}', o))]
        if not objs:
            continue
        a = f'/work/lib/{b}'
        sh.append(f'rm -f {a} && ar crs {a} {" ".join(objs)}')
        archives.append(a)
    if p is None:
        sh.append(f'g++-4.8 -m32 -shared -o /work/{mod}.so -Wl,--emit-relocs -Wl,-Map,/work/{mod}.so.map '
                  f'-Wl,--allow-multiple-definition -static-libgcc -Wl,--whole-archive {" ".join(archives)} '
                  f'-Wl,--no-whole-archive')
        return '\n'.join(sh), len(archives), len(libs)
    objs = [f'obj_{VAR}/{o}' for o in p['objs'] if os.path.exists(os.path.join(SNAP, p['projdir'], f'obj_{VAR}', o))]
    sh.append(f'cd /work/src/{p["projdir"]}')
    sh.append(f'g++-4.8 -m32 -shared -o /work/{mod}.so -Wl,--emit-relocs -Wl,-Map,/work/{mod}.so.map '
              f'-static-libgcc {" ".join(objs)} -Wl,--start-group {" ".join(archives)} -Wl,--end-group')
    return '\n'.join(sh), len(objs), len(p['objs'])


def link(mods):
    libidx = lib_projects(SNAP)
    os.makedirs(os.path.join(ROOT, 'lib'), exist_ok=True)
    st = {}
    sp = os.path.join(ROOT, 'links.json')
    if os.path.exists(sp):
        st = json.load(open(sp))
    for mod in mods:
        sh, have, want = link_script(mod, libidx)
        script = os.path.join(ROOT, f'link_{mod}.sh')
        open(script, 'w').write(sh + '\n')
        r = subprocess.run(['docker', 'run', '--rm', '--platform', 'linux/amd64', '-v', f'{ROOT}:/work', IMAGE,
                            'bash', f'/work/link_{mod}.sh'], capture_output=True, text=True)
        ok = r.returncode == 0 and os.path.exists(path(mod))
        st[mod] = dict(objects=have, makefile_objects=want, ok=ok, makefile='/'.join(bmscfg.CREF[mod]),
                       when=time.strftime('%Y-%m-%d %H:%M'))
        print(f'{mod}: {have}/{want} objects, link {"ok" if ok else "FAILED"}', flush=True)
        if not ok:
            print(r.stdout[-2000:], r.stderr[-4000:])
    json.dump(st, open(sp, 'w'), indent=1)


def main(argv):
    cmd, mods = argv[0], argv[1:]
    os.makedirs(ROOT, exist_ok=True)
    if mods == ['all']:
        mods = list(bmscfg.CREF)
    if cmd == 'snapshot':
        snapshot(mods)
    elif cmd == 'link':
        link(mods)
    elif cmd == 'status':
        sp = os.path.join(ROOT, 'links.json')
        print(open(sp).read() if os.path.exists(sp) else 'no links yet')


if __name__ == '__main__':
    main(sys.argv[1:])
