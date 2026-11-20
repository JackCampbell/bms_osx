#!/usr/bin/env python3
"""Compile and match the bms-cb-ai lane's TUs against retail server_srv.so.

usage: cb.py build [tu-substr ...]     compile TUs (default: all lane files) into game/server/obj_cbai/
       cb.py match [--json F] [tu-substr ...]   per-TU table: retail functions exact / present / missing
       cb.py todo <tu-substr> [-a]     retail functions of one TU with our status (-a: include exact)
       cb.py diff <tu-substr> <regex> [lines]   side-by-side disassembly (fndiff.py)
       cb.py tdiff <tu-substr> <mangled|/regex/> [-n N] [--retail-only]   symbolized side-by-side (tdiff.py)
       cb.py variants <tu-substr> <fn-regex> <src.cpp ...>   compile candidate copies of a TU, report matches
       cb.py hvariants <tu-substr> <fn-regex> <header> <hdr.h ...>   same, with header variants
       cb.py rmiss <tu-substr ...>     annotated retail disassembly of every non-exact function
       cb.py dec <tu-substr ...> [-a]  headless-Ghidra C of non-exact (-a: all) retail functions -> DEC/<tu>.c
       cb.py stop                      stop the persistent scout container

The compile command is the server lane's logged one (recipe r3, server_bms.vpc defines); the
lane file list is /Volumes/Storage/sco/bms-survey/briefs/crowbar-server-ai.txt (copied to files.txt).
Env: JOBS (default 2; variants 3), CPUS (container CPU cap, default 2).
"""
import collections
import re
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
LINUX = os.path.join(TREE, 'devtools', 'bytematch', 'bms', 'linux')
sys.path.insert(0, LINUX)
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
IMAGE_AMD64 = 'registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0'
IMAGE_I386 = 'registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0'
CONTAINER = 'bms-cb-ai-r3-scout'
OBJ = os.path.join(TREE, 'game', 'server', 'obj_cbai')
DEC = '/Volumes/Expansion/mac-ports/blackmesa-work/cb-ai/ghidra/dec'
MANIFEST = os.path.join(TREE, 'devtools', 'bytematch', 'bms', 'manifest-server', 'server.manifest.json')
FILES = [l.strip() for l in open(os.path.join(HERE, 'files.txt')) if l.strip()]
CMD = open(os.path.join(HERE, 'compile_cmd.txt')).read().strip()


def objname(f):
    return os.path.splitext(os.path.basename(f))[0] + '.o'


def select(args):
    if not args:
        return FILES
    out = [f for f in FILES if any(a in f for a in args)]
    if not out:
        sys.exit(f'no lane file matches {args}')
    return out


def _docker_run(name, image, workdir, bash_cmd):
    cpus = os.environ.get('CPUS', '2')
    return subprocess.run(
        ['docker', 'run', '--rm', '--name', name, '--platform', 'linux/amd64',
         '--cpus', cpus,
         '-v', f'{TREE}:/workspace/src',
         '-v', f'{LINUX}/fake_cpuinfo:/proc/cpuinfo:ro',
         '-w', workdir, image, 'bash', '-c', bash_cmd],
        capture_output=True, text=True)


def _run_compile_script(script_rel, stems, jobs, tag):
    fastas = os.environ.get('FASTAS', '1') != '0'
    pid = os.getpid()
    cc_image = IMAGE_AMD64 if fastas else IMAGE_I386
    r = _docker_run(
        f'bms-cb-ai-r3-{tag}-cc-{pid}', cc_image, '/workspace/src/game/server',
        f'tr "\\n" "\\0" < {script_rel} | xargs -0 -P{jobs} -I{{}} bash -c "{{}}"')
    if fastas and stems:
        as_script = os.path.join(OBJ, f'as_{tag}_{pid}.sh')
        as_rel = f'obj_cbai/as_{tag}_{pid}.sh'
        with open(as_script, 'w') as fh:
            for st in stems:
                fh.write(f'[ -f obj_cbai/{st}.s ] && as --32 -o obj_cbai/{st}.o obj_cbai/{st}.s && rm -f obj_cbai/{st}.s\n')
        _docker_run(
            f'bms-cb-ai-r3-{tag}-as-{pid}', IMAGE_I386, '/workspace/src/game/server',
            f'tr "\\n" "\\0" < {as_rel} | xargs -0 -P{jobs} -I{{}} bash -c "{{}}"')
        try:
            os.remove(as_script)
        except FileNotFoundError:
            pass
    return r


def build(files):
    os.makedirs(OBJ, exist_ok=True)
    jobs = int(os.environ.get('JOBS', '2'))
    fastas = os.environ.get('FASTAS', '1') != '0'
    lines = []
    stems = []
    for f in files:
        o = objname(f)
        st = o[:-2]
        stems.append(st)
        if fastas:
            lines.append(f'{CMD} -S -o obj_cbai/{st}.s /workspace/src/game/server/../../{f} '
                         f'> obj_cbai/{st}.log 2>&1 || echo "FAILED {f}"')
        else:
            lines.append(f'{CMD} -o obj_cbai/{o} -c /workspace/src/game/server/../../{f} '
                         f'> obj_cbai/{st}.log 2>&1 || echo "FAILED {f}"')
    script = os.path.join(OBJ, 'build.sh')
    with open(script, 'w') as fh:
        fh.write('\n'.join(lines) + '\n')
    for f in files:
        st = objname(f)[:-2]
        for ext in ('.o', '.s'):
            try:
                os.remove(os.path.join(OBJ, st + ext))
            except FileNotFoundError:
                pass
    r = _run_compile_script('obj_cbai/build.sh', stems, jobs, 'build')
    failed = [l for l in r.stdout.splitlines() if l.startswith('FAILED')]
    for l in failed:
        f = l.split()[1]
        print(l)
        log = open(os.path.join(OBJ, objname(f)[:-2] + '.log')).read()
        errs = [x for x in log.splitlines() if ' error' in x or 'error:' in x]
        print('\n'.join(errs[:15]))
    return not failed


def manifest_tus():
    d = json.load(open(MANIFEST))
    ff = d['function_fields']
    by = {}
    for t in d['tus']:
        by[t['file']] = [dict(zip(ff, f)) for f in t['functions']]
    return by


def our_functions(f, refs=True):
    import fnmatch_named as fm
    p = os.path.join(OBJ, objname(f))
    if not os.path.exists(p):
        return None
    return fm.obj_functions(p, refs=refs)


_ALL = {}


def all_functions(refs=True):
    """name -> function over every lane object (functions the manifest puts in a neighbouring TU)."""
    if refs not in _ALL:
        d = {}
        for f in FILES:
            for fn in our_functions(f, refs=refs) or []:
                d.setdefault(fn['name'], fn)
        _ALL[refs] = d
    return _ALL[refs]


def _check_exact(R, fn, addr, rb, strict=True):
    import fnmatch_named as fm
    if strict:
        return fm.strict_exact(R, fn, addr, rb)
    return fn['size'] == len(rb) and fm.masked_eq(rb, fn['code'], fn['mask'])


def status_rows(R, f, mfuncs, strict=True):
    import fnmatch_named as fm
    ours = our_functions(f, refs=strict)
    by = dict(all_functions(refs=strict))
    for fn in ours or []:
        by[fn['name']] = fn
    rows = []
    for m in mfuncs:
        fn = by.get(m['name'])
        st = 'missing'
        if fn is not None:
            rb = fm.retail_bytes(R, m['srv'], m['size'])
            if _check_exact(R, fn, m['srv'], rb, strict=strict):
                st = 'exact'
            elif strict and fn['size'] == m['size'] and fm.masked_eq(rb, fn['code'], fn['mask']):
                tbad, _ = fm.target_misses(R, fn, m['srv'], rb)
                lbad = fm.literal_misses(R, fn, rb)
                parts = []
                if tbad:
                    parts.append(f'tgt:{len(tbad)}')
                if lbad:
                    parts.append(f'lit:{len(lbad)}')
                st = f"strict_miss({','.join(parts)})"
            else:
                st = f"diff({fn['size']}/{m['size']} {fm.classify(fn['code'], rb)})"
        rows.append((m, st))
    return rows, ours is not None


def match(files, jsonpath=None, strict=True):
    import fnmatch_named as fm
    R = fm.load_retail(RETAIL, targets=strict)
    mt = manifest_tus()
    tot = collections.Counter()
    out = {}
    for f in files:
        rows, built = status_rows(R, f, mt[f], strict=strict)
        n = len(rows); nb = sum(m['size'] for m, _ in rows)
        ex = [m for m, s in rows if s == 'exact']
        pres = [m for m, s in rows if s != 'missing']
        eb = sum(m['size'] for m in ex)
        full = n == len(ex)
        tot.update(n=n, nb=nb, ex=len(ex), eb=eb, pres=len(pres), full=int(full), tus=1)
        out[f] = dict(n=n, bytes=nb, exact=len(ex), exact_bytes=eb, present=len(pres), full=full,
                      built=built, misses=[m['name'] for m, s in rows if s != 'exact'])
        flag = 'FULL' if full else ('    ' if built else 'NOBJ')
        print(f"{flag} {len(ex):4}/{n:<4} {eb:7}/{nb:<7} present={len(pres):4}  {f}")
    pct = lambda a, b: 100.0 * a / b if b else 0
    mode = 'STRICT' if strict else 'OLD'
    print(f"TOTAL [{mode}] functions {tot['ex']}/{tot['n']} ({pct(tot['ex'], tot['n']):.1f}%) "
          f"bytes {tot['eb']}/{tot['nb']} ({pct(tot['eb'], tot['nb']):.1f}%) "
          f"full TUs {tot['full']}/{tot['tus']}")
    if jsonpath:
        json.dump(out, open(jsonpath, 'w'), indent=1)


def todo(files, show_all, strict=True):
    import fnmatch_named as fm
    R = fm.load_retail(RETAIL, targets=strict)
    mt = manifest_tus()
    for f in files:
        print('==', f)
        rows, _ = status_rows(R, f, mt[f], strict=strict)
        for m, s in rows:
            if s == 'exact' and not show_all:
                continue
            print(f"{m['srv']:#09x} {m['size']:6} {m['phase']:5} {s:28} {m['dem']}")


def variants(f, pattern, sources):
    """Compile candidate copies of TU f (placed next to it) and report pattern-matching functions."""
    import re
    import shutil
    import fnmatch_named as fm
    d = os.path.dirname(os.path.join(TREE, f))
    stem = os.path.splitext(os.path.basename(f))[0]
    fastas = os.environ.get('FASTAS', '1') != '0'
    tmp = []
    lines = []
    stems = []
    for i, src in enumerate(sources):
        name = f'{stem}__v{i}.cpp'
        shutil.copy(src, os.path.join(d, name))
        rel = os.path.relpath(os.path.join(d, name), TREE)
        vst = f'__{stem}_v{i}'
        stems.append(vst)
        tmp.append((src, os.path.join(d, name), os.path.join(OBJ, f'{vst}.o')))
        if fastas:
            lines.append(f'{CMD} -S -o obj_cbai/{vst}.s /workspace/src/game/server/../../{rel} '
                         f'> obj_cbai/{vst}.log 2>&1 || echo "FAILED {i}"')
        else:
            lines.append(f'{CMD} -o obj_cbai/{vst}.o -c /workspace/src/game/server/../../{rel} '
                         f'> obj_cbai/{vst}.log 2>&1 || echo "FAILED {i}"')
    os.makedirs(OBJ, exist_ok=True)
    with open(os.path.join(OBJ, f'variants_{stem}.sh'), 'w') as fh:
        fh.write('\n'.join(lines) + '\n')
    jobs = int(os.environ.get('JOBS', '3'))
    _run_compile_script(f'obj_cbai/variants_{stem}.sh', stems, jobs, f'var-{stem}')
    R = fm.load_retail(RETAIL, targets=True)
    rx = re.compile(pattern)
    for i, (src, copy, obj) in enumerate(tmp):
        os.remove(copy)
        if not os.path.exists(obj):
            print(f'{src}: FAILED')
            continue
        res = []
        for fn in fm.obj_functions(obj, refs=True):
            if not rx.search(fn['name']):
                continue
            st = 'missing'
            for addr, size in R['names'].get(fn['name'], []):
                rb = fm.retail_bytes(R, addr, size)
                if fm.strict_exact(R, fn, addr, rb):
                    st = 'exact'
                elif size == fn['size'] and fm.masked_eq(rb, fn['code'], fn['mask']):
                    st = 'strict_miss'
                else:
                    n = min(size, fn['size'])
                    bad = sum(1 for k in range(n) if rb[k] != fn['code'][k] and fn['mask'][k])
                    st = f"diff {fn['size']}/{size} ({bad} bytes differ)"
            res.append(f"{fn['name'][:60]}={st}")
        print(f'{src}: ' + ', '.join(res))


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    cmd, rest = a[0], a[1:]
    if cmd == 'stop':
        subprocess.run(['docker', 'rm', '-f', CONTAINER], capture_output=True)
        return
    if cmd == 'build':
        ok = build(select(rest))
        sys.exit(0 if ok else 1)
    elif cmd == 'match':
        strict = '--old' not in rest
        rest = [x for x in rest if x != '--old']
        jp = None
        if rest[:1] == ['--json']:
            jp, rest = rest[1], rest[2:]
        match(select(rest), jp, strict=strict)
    elif cmd == 'todo':
        show = '-a' in rest
        strict = '--old' not in rest
        rest = [x for x in rest if x not in ('-a', '--old')]
        todo(select(rest), show, strict=strict)
    elif cmd == 'diff':
        f = select(rest[:1])[0]
        subprocess.call([os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python'),
                         os.path.join(LINUX, 'fndiff.py'), RETAIL, os.path.join(OBJ, objname(f))] + rest[1:])
    elif cmd == 'tdiff':
        f = select(rest[:1])[0]
        subprocess.call([os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python'),
                         os.path.join(HERE, 'tdiff.py'), RETAIL, os.path.join(OBJ, objname(f))] + rest[1:])
    elif cmd == 'rmiss':
        import fnmatch_named as fm
        R = fm.load_retail(RETAIL, targets=True)
        mt = manifest_tus()
        names = []
        for f in select(rest):
            rows, _ = status_rows(R, f, mt[f], strict=True)
            names += ['^' + re.escape(m['name']) + '$' for m, s in rows if s != 'exact' and m['phase'] != 'startup']
        if names:
            subprocess.call([os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python'),
                             os.path.join(HERE, '..', 'server', 'rdis.py'), '--max', '500'] + names)
    elif cmd == 'dec':
        import fnmatch_named as fm
        R = fm.load_retail(RETAIL, targets=True)
        mt = manifest_tus()
        show = '-a' in rest
        rest = [x for x in rest if x != '-a']
        os.makedirs(DEC, exist_ok=True)
        for f in select(rest):
            rows, _ = status_rows(R, f, mt[f], strict=True)
            stem = os.path.splitext(os.path.basename(f))[0]
            lst = os.path.join(DEC, stem + '.lst')
            with open(lst, 'w') as fh:
                for m, s in rows:
                    if show or s != 'exact':
                        fh.write(f"{m['srv']:#x} {m['dem']}\n")
            subprocess.call([os.path.join(HERE, 'ghidra', 'decomp.sh'), lst, os.path.join(DEC, stem + '.c')])
            print(os.path.join(DEC, stem + '.c'))
    elif cmd == 'variants':
        variants(select(rest[:1])[0], rest[1], rest[2:])
    elif cmd == 'vmatch':
        # vmatch <tu> <obj.o ...>: score variant objects against the TU's retail functions
        import fnmatch_named as fm
        R = fm.load_retail(RETAIL, targets=True)
        f = select(rest[:1])[0]
        mfuncs = manifest_tus()[f]
        base, _ = status_rows(R, f, mfuncs, strict=True)
        base = {m['name']: s for m, s in base}
        for obj in rest[1:]:
            ours = {fn['name']: fn for fn in fm.obj_functions(obj, refs=True)}
            ex, moved = 0, []
            for m in mfuncs:
                fn = ours.get(m['name']) or all_functions(refs=True).get(m['name'])
                st = 'missing'
                if fn is not None:
                    rb = fm.retail_bytes(R, m['srv'], m['size'])
                    if fm.strict_exact(R, fn, m['srv'], rb):
                        st = 'exact'
                    elif fn['size'] == m['size'] and fm.masked_eq(rb, fn['code'], fn['mask']):
                        st = 'strict_miss'
                    else:
                        st = f"diff({fn['size']}/{m['size']})"
                ex += st == 'exact'
                if (st == 'exact') != (base[m['name']] == 'exact') or (st != 'exact' and st[:12] != base[m['name']][:12]):
                    moved.append(f"   {base[m['name']][:16]:16} -> {st:16} {m['dem'][:70]}")
            print(f'{obj}: {ex}/{len(mfuncs)} exact')
            print('\n'.join(moved))
    elif cmd == 'hvariants':
        # header variants: each TU copy includes a copy of the header right after cbase.h,
        # so the header's include guard skips the real one
        import tempfile
        f = select(rest[:1])[0]
        hdr = rest[2]
        src = open(os.path.join(TREE, f)).read()
        hdir = os.path.dirname(os.path.join(TREE, hdr))
        hstem = os.path.splitext(os.path.basename(hdr))[0]
        tmpd = tempfile.mkdtemp(prefix='cbai_hv')
        copies, hcopies = [], []
        for i, hv in enumerate(rest[3:]):
            hname = f'{hstem}__hv{i}.h'
            shutil_copy = __import__('shutil').copy
            shutil_copy(hv, os.path.join(hdir, hname))
            hcopies.append(os.path.join(hdir, hname))
            p = os.path.join(tmpd, f'v{i}.cpp')
            open(p, 'w').write(src.replace('#include "cbase.h"\n', f'#include "cbase.h"\n#include "{hname}"\n', 1))
            copies.append(p)
        try:
            variants(f, rest[1], copies)
        finally:
            for h in hcopies:
                os.remove(h)
    elif cmd == 'stop':
        subprocess.run(['docker', 'rm', '-f', CONTAINER])
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
