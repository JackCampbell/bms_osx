#!/usr/bin/env python3
"""After the int15 build: prove no object or linked output is stale.

usage: check_fresh.py <build-start-stamp>
  - every object whose dependency file (or whose precompiled header's) names a file changed since
    BASE is newer than the stamp, and it and its precompiled header are newer than the last change
    of every such file (commit time, or modification time while the file is uncommitted). Builds
    here ran while sources were still being edited, so the stamp alone proves nothing;
  - every linked output in the object dirs is newer than the stamp;
  - the object set of every project equals its makefile's rule set (hand-written makefiles: their
    source list).
LINUX_NOOP="file ..." names files whose later edit the i386 compiler cannot see: linux_view.py
must show the same text on the same lines as in BASE, and an object older than such an edit is
accepted only when its loadable sections and relocations equal int14's (object_diff.py)."""
import glob, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.normpath(os.path.join(HERE, '..', '..', 'linux')))
import plan as plan_mod  # noqa: E402
sys.path.insert(0, HERE)
import linux_view, object_diff  # noqa: E402
exec(open(os.path.join(HERE, 'prepare_objs.py')).read().split("changed = set(")[0].split("apply = ")[0])
changed_l = {c.lower() for c in subprocess.check_output(
    ['git', '-C', SRC, 'diff', '--name-only', BASE]).decode().split()}


def deps(pfile, projdir):
    text = open(pfile, errors='replace').read().replace('\\\n', ' ')
    first = text.split('\n', 1)[0]
    out = set()
    for tok in first.split(':', 1)[1].split() if ':' in first else []:
        if not tok.startswith('/'):
            tok = os.path.join('/workspace/src', projdir, tok)
        tok = os.path.normpath(tok)
        if tok.startswith('/workspace/src/'):
            out.add(tok[len('/workspace/src/'):].lower())
    return out


stamp = os.path.getmtime(sys.argv[1])
# Commit times, not file times: prepare_objs.py rewrites file times before each pass.
dirty = {c.lower() for c in subprocess.check_output(['git', '-C', SRC, 'diff', '--name-only', 'HEAD']).decode().split()}
source_time = {}
for name in subprocess.check_output(['git', '-C', SRC, 'diff', '--name-only', BASE]).decode().split():
    path = os.path.join(SRC, name)
    if not os.path.isfile(path):
        continue
    if name.lower() in dirty:
        source_time[name.lower()] = os.path.getmtime(path)
    else:
        source_time[name.lower()] = int(subprocess.check_output(
            ['git', '-C', SRC, 'log', '-1', '--format=%ct', 'HEAD', '--', name]).decode())
noop = {}
for name in os.environ.get('LINUX_NOOP', '').split():
    old = subprocess.check_output(['git', '-C', SRC, 'show', '%s:%s' % (BASE, name)])
    new = open(os.path.join(SRC, name), 'rb').read()
    if linux_view.view(old, linux_view.UNSET) != linux_view.view(new, linux_view.UNSET):
        sys.exit('LINUX_NOOP %s: the i386 view differs from %s' % (name, BASE))
    noop[name.lower()] = name
accepted = []


def same_as_int14(obj):
    rel = os.path.relpath(obj, OBJS)
    old = os.path.join(os.path.dirname(OBJS), '..', 'int14', 'objs', rel)
    return os.path.exists(old) and object_diff.sections(old) == object_diff.sections(obj)


def excused(older, obj):
    if older and set(older) <= set(noop) and same_as_int14(obj):
        accepted.append(os.path.relpath(obj, OBJS))
        return True
    return False


n = dict(objs=0, affected=0, rebuilt=0, linked=0)
bad = []
seen_changed = set()
for line in open(PLAN):
    if line.startswith('#') or not line.strip():
        continue
    projdir, mak, kind, config, output, suffix = line.rstrip('\n').split('\t')[:6]
    suffix = '' if suffix == '-' else suffix
    d = os.path.join(OBJS, '%s_obj_%s%s' % (projdir.replace('/', '_'), VAR, suffix))
    mk = open(os.path.join(SRC, projdir, mak), errors='replace').read()
    rules = {m.group(1) for m in re.finditer(r'^\$\(OBJ_DIR\)/(\S+)\.o :', mk, re.M)}
    if not rules:  # hand-written makefile (GameUI2, BlackMesaUI, vaudio_vorbis)
        rules = {os.path.splitext(os.path.basename(x))[0]
                 for x in plan_mod.parse(SRC, projdir, mak)['sources']}
    pch_of = dict(re.findall(r'^\$\(OBJ_DIR\)/(\S+)\.o : TARGET_PCH_FILE = \$\(OBJ_DIR\)/(\S+)$', mk, re.M))
    objs = {os.path.basename(p)[:-2] for p in glob.glob(d + '/*.o')}
    if objs != rules:
        bad.append('%s: object set differs: missing %s extra %s' % (mak, sorted(rules - objs), sorted(objs - rules)))
    pchdeps = {}
    for h in set(pch_of.values()):
        pf = os.path.join(d, h + '.P')
        pchdeps[h] = deps(pf, projdir) if os.path.exists(pf) else None
        if pchdeps[h] is None:
            bad.append('%s: no dependency file for precompiled header %s' % (mak, h))
    for o in sorted(objs):
        n['objs'] += 1
        p = os.path.join(d, o + '.o')
        fresh = os.path.getmtime(p) > stamp
        n['rebuilt'] += fresh
        pf = os.path.join(d, o + '.P')
        if not os.path.exists(pf):
            pf = os.path.join(d, o + '.d')
        ds = deps(pf, projdir) if os.path.exists(pf) else set()
        built = os.path.getmtime(p)
        own, header, header_built = ds & changed_l, set(), None
        if o in pch_of:
            header = (pchdeps.get(pch_of[o]) or set()) & changed_l
            gch = os.path.join(d, pch_of[o] + '.gch')
            if os.path.exists(gch):
                header_built = os.path.getmtime(gch)
        hit = own | header
        if hit:
            n['affected'] += 1
            seen_changed |= hit
            if not fresh:
                bad.append('%s: stale %s.o (%s)' % (mak, o, sorted(hit)[:3]))
            # Each output is compared with the files it was built from: an unaffected precompiled
            # header keeps its old time while the objects that use it are rebuilt.
            older = sorted(h for h in own if source_time.get(h, 0) > built)
            if older and not excused(older, p):
                bad.append('%s: %s.o is older than %s' % (mak, o, older[:3]))
            if header_built is not None:
                older = sorted(h for h in header if source_time.get(h, 0) > header_built)
                if older and not excused(older, p):
                    bad.append('%s: %s.gch (used by %s.o) is older than %s' % (mak, pch_of[o], o, older[:3]))
    outs = [p for p in glob.glob(d + '/*') if p.endswith('.so') or os.path.basename(p) == os.path.basename(output)
            and not p.endswith('.a')]
    for p in outs:
        n['linked'] += 1
        if os.path.getmtime(p) <= stamp:
            bad.append('%s: linked output not rebuilt: %s' % (mak, p))
print('objects %(objs)d, rebuilt %(rebuilt)d, depending on a changed file %(affected)d, linked outputs %(linked)d' % n)
print('changed files seen in dependencies:', len(seen_changed))
src = {c for c in changed_l if c.endswith(('.cpp', '.h', '.c', '.vpc'))}
print('changed source/header files in no dependency list:', sorted(src - seen_changed))
if noop:
    print('Linux-neutral edits (%s): %d objects built before them, each equal to int14' % (
        ' '.join(sorted(noop.values())), len(set(accepted))))
print('\n'.join(bad) if bad else 'OK: no stale object or output')
sys.exit(1 if bad else 0)
