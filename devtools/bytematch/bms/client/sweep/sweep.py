#!/usr/bin/env python3
"""sweep.py: automated source-variant sweep for one or more near-miss functions (see README.md).

usage: sweep.py [options] <src.cpp> <retail-mangled>[,<more>] [<method-spec>]
       sweep.py [options] --list FILE        (lines: '<src.cpp> <retail-mangled>[,<more>] [method-spec]')

For each job: find the method (srcxf.find_method), write one whole-file copy per transform site (plus one
copy per family with all its non-overlapping sites), compile all copies in one container with the module's
compile command, and score each object against retail: differing symbolic lines of the target functions,
target byte-exact, and functions of the whole TU that become exact / stop being exact compared with the
unmodified copy. Then (unless --no-combine) a second round stacks the improving edits best first.

Environment / options (defaults are the cb-weapons3 server setup):
  --cmd FILE      compile command with @SRC@ and @OBJ@ (container paths); SWEEP_CMD
  --retail SO     retail ELF with symbols (a `_srv` module); SWEEP_RETAIL
  --map FILE      extra `ADDR NAME SIZE` map for stripped modules (repeatable)
  --lane NAME     container-name prefix (bms-<lane>-sweep-<pid>); SWEEP_LANE
  --image IMG     build image; IMAGE.  CPUS (default 2, the coordinator's cap), JOBS (default 3)
  -t FAMILIES     comma list of srcxf families (nest,swapcmp,swapar,incr,fn,ret,brk,hoist); default all
  --max N         at most N single-site variants per job (default 80; families are taken round robin)
  --out DIR       output root (default <tree>/obj_logs/sweep); one subdirectory per job
  --apply LABELS  write the variant made of these labels (comma list) into the real source and exit
"""
import argparse
import collections
import difflib
import hashlib
import os
import pickle
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import srcxf  # noqa: E402

MOUNT = '/workspace/src'
DEF_RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
DEF_MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.retail.map.r3c'
DEF_CMD = os.path.join(HERE, 'client_cmd.txt')
CLONE = re.compile(r'\.(part|isra|constprop)\.\d+$')
CDN = re.compile(r'([CD])[0-2]E')


def tree_root(path):
    if os.environ.get('SWEEP_TREE'):
        return os.path.abspath(os.environ['SWEEP_TREE'])
    return subprocess.run(['git', '-C', os.path.dirname(os.path.abspath(path)), 'rev-parse', '--show-toplevel'],
                          capture_output=True, text=True, check=True).stdout.strip()


# ---------------------------------------------------------------- retail side (cached)

def load_retail_all(so, maps, cache_dir):
    st = os.stat(so)
    key = hashlib.md5(('%s %d %d %s' % (so, st.st_mtime, st.st_size, ' '.join(maps))).encode()).hexdigest()[:12]
    cache = os.path.join(cache_dir, 'retail-%s-%s.pkl' % (os.path.basename(so), key))
    if os.path.exists(cache):
        return pickle.load(open(cache, 'rb'))
    sys.path.insert(0, os.path.join(HERE, '..', '..', 'linux'))
    sys.path.insert(0, os.path.join(HERE, '..', '..', 'server'))
    from fnmatch_named import load_retail
    import fdiff
    R = load_retail(so, maps)
    im = fdiff.Image(so)
    im.names = {n: v[0] for n, v in R['names'].items()}
    im.secs = [(a, n, name, None) for a, n, name, _ in im.secs]
    os.makedirs(cache_dir, exist_ok=True)
    pickle.dump((R, im), open(cache, 'wb'))
    return R, im


class Scorer:
    def __init__(self, so, maps, cache_dir):
        sys.path.insert(0, os.path.join(HERE, '..', '..', 'linux'))
        import fdiff
        from fnmatch_named import obj_functions, masked_eq, retail_bytes
        self.fdiff, self.obj_functions, self.masked_eq, self.retail_bytes = fdiff, obj_functions, masked_eq, retail_bytes
        self.R, self.im = load_retail_all(so, maps, cache_dir)
        self.rlines = {}

    def retail_name(self, name, ours):
        if name in self.R['names']:
            return name
        if CLONE.search(name):
            k = CLONE.sub(r'.\1.', name)
            c = [n for n in self.R['names'] if CLONE.search(n) and CLONE.sub(r'.\1.', n) == k and n not in ours]
            if len(c) == 1:
                return c[0]
        return None

    FF = bytes.maketrans(b'\x01', b'\xff')

    def exact(self, fn, rname):
        for addr, size in self.R['names'][rname]:
            if size == fn['size']:
                rb = self.retail_bytes(self.R, addr, size)
                if rb is None:
                    continue
                x = int.from_bytes(rb, 'little') ^ int.from_bytes(fn['code'], 'little')
                if not x or not x & int.from_bytes(fn['mask'].translate(self.FF), 'little'):
                    return True
        return False

    def diff_lines(self, objpath, oname, rname):
        if rname not in self.rlines:
            addr, size = self.R['names'][rname][0]
            self.rlines[rname] = [CDN.sub(r'\1xE', k) for _, _, k in self.fdiff.retail_lines(self.im, addr, size)]
        rl = self.rlines[rname]
        o = self.fdiff.Obj(objpath)
        for name, shndx, start, size in o.funcs:
            if name == oname:
                ol = [CDN.sub(r'\1xE', k) for _, _, k in o.lines(shndx, start, size)]
                sm = difflib.SequenceMatcher(None, ol, rl, autojunk=False)
                return sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != 'equal'), size
        return 99999, 0

    def score(self, objpath, targets, srcname=None):
        fns = {}
        for f in self.obj_functions(objpath):
            if srcname and f['name'].startswith('_GLOBAL__sub_I_'):
                f['name'] = '_GLOBAL__sub_I_' + srcname     # GCC names it after the compiled copy
            fns.setdefault(f['name'], f)
        exact = set()
        for name, f in fns.items():
            r = self.retail_name(name, fns)
            if r and self.exact(f, r):
                exact.add(r)
        tg = []
        for t in targets:
            oname = t if t in fns else next((n for n in fns if self.retail_name(n, fns) == t), None)
            if oname is None:
                tg.append((99999, 0, False))
                continue
            d, size = self.diff_lines(objpath, oname, t)
            tg.append((0 if t in exact else max(d, 1), size, t in exact))
        return dict(exact=exact, targets=tg, total=sum(x[0] for x in tg))


# ---------------------------------------------------------------- variants and compile

def pick(items, maxn):
    """round robin over families so a big family doesn't crowd out the others"""
    fam = collections.OrderedDict()
    for it in items:
        fam.setdefault(srcxf.label(it).split(':')[0].split('.')[0], []).append(it)
    out = []
    while len(out) < min(maxn, len(items)):
        for v in fam.values():
            if v and len(out) < maxn:
                out.append(v.pop(0))
    return out


def hand_variants(lines, head, cb, vfile):
    """VARIANTS = { key: [(old, new), ...] } from vfile: literal replacements inside the method text (all
    must apply); each becomes one Edit over the whole method, labelled 'v:<key>'"""
    ns = {'__file__': os.path.abspath(vfile)}
    exec(open(vfile).read(), ns)
    body = '\n'.join(lines[head:cb + 1])
    out = []
    for key, edits in ns['VARIANTS'].items():
        b = body
        for old, new in edits:
            if old not in b:
                print('variant %s: %r not found, skipped' % (key, old[:60]), file=sys.stderr)
                b = None
                break
            b = b.replace(old, new)
        if b is not None and edits:
            out.append(srcxf.Edit(head, cb + 1, b.split('\n'), 'v:%s' % key))
    return out


def union(items):
    chosen = []
    for it in items:
        if not any(srcxf.overlaps(it, c) for c in chosen):
            chosen.append(it)
    return chosen


def first_header(src, cmd, tree):
    """(container path of the TU's first quoted include, its name) if it can be precompiled"""
    for l in open(src):
        m = re.match(r'^\s*#\s*include\s+"([^"]+)"', l)
        if m:
            name = m.group(1)
            dirs = [os.path.dirname(src)] + [d.replace(MOUNT, tree, 1) for d in re.findall(r'-I\s*(\S+)', cmd)]
            for d in dirs:
                if os.path.exists(os.path.join(d, name)):
                    return os.path.join(d, name).replace(tree, MOUNT, 1), name
            return None
        if re.match(r'^\s*[^\s/#]', l):
            return None
    return None


def compile_all(files, tree, cmdfile, a):
    cmd = open(cmdfile).read().strip()
    cmd = cmd.replace('-gdwarf-4 -g2', '').replace('-fvar-tracking-assignments', '')
    logdir = os.path.join(a.out, '_scripts')
    os.makedirs(logdir, exist_ok=True)
    stamp = '%d_%d' % (os.getpid(), int(time.time() * 1000))
    script = os.path.join(logdir, 'c%s.lst' % stamp)
    driver = os.path.join(logdir, 'c%s.sh' % stamp)
    pre = []
    hdr = None if a.no_pch else first_header(files[0][1], cmd, tree)
    if hdr:
        # one precompiled header per (command, header); a copy in the job directory is found before the
        # real header because quoted includes search the including file's directory first
        key = hashlib.md5((cmd + hdr[0]).encode()).hexdigest()[:10]
        pch = '%s/%s/%s.gch' % (os.path.relpath(a.out, tree), '_pch/' + key, hdr[1])
        c = re.sub(r'\s-o\s+@OBJ@', ' ', cmd).replace('-c @SRC@', '').replace('@SRC@', '')
        c += ' -x c++-header %s -o %s/%s.tmp' % (hdr[0], MOUNT, pch)
        pre.append('mkdir -p %s/%s' % (MOUNT, os.path.dirname(pch)))
        pre.append('[ -s %s/%s ] || { %s > %s/%s.err 2>&1 && mv %s/%s.tmp %s/%s; }' % (
            MOUNT, pch, c, MOUNT, pch, MOUNT, pch, MOUNT, pch))
        for jd in sorted({os.path.dirname(p) for p, _ in files}):
            src_, dst = '%s/%s' % (MOUNT, pch), '%s/%s/%s.gch' % (MOUNT, os.path.relpath(jd, tree), hdr[1])
            pre.append('[ -s %s ] && { ln -f %s %s 2>/dev/null || cp %s %s; }' % (src_, src_, dst, src_, dst))
    with open(script, 'w') as f:
        for path, orig in files:
            rel = os.path.relpath(path, tree)
            b = rel[:-4]
            c = cmd.replace('@SRC@', '%s/%s' % (MOUNT, rel)).replace('@OBJ@', '%s/%s.%s' % (MOUNT, b, 's -S' if a.as_image else 'o'))
            c += ' -iquote %s/%s' % (MOUNT, os.path.dirname(os.path.relpath(orig, tree)))
            f.write('( %s %s > %s/%s.err 2>&1 || rm -f %s/%s.[os] )\n' % (c, os.environ.get('EXTRA', ''), MOUNT, b, MOUNT, b))
    for path, _ in files:
        o = path[:-4] + '.o'
        if os.path.exists(o):
            os.remove(o)
    name = 'bms-%s-sweep-%d' % (a.lane, os.getpid())
    with open(driver, 'w') as f:
        f.write(''.join(p + '\n' for p in pre))
        f.write("cat %s/%s | xargs -d '\\n' -P %s -I{} bash -c '{}'\n" % (MOUNT, os.path.relpath(script, tree),
                                                                      os.environ.get('JOBS', '3')))
    subprocess.run(['docker', 'run', '--rm', '--cpus', str(os.environ.get('CPUS', '2')), '--name', name,
                    '--platform', 'linux/amd64', '-v', '%s:%s' % (tree, MOUNT), a.image, 'bash',
                    '%s/%s' % (MOUNT, os.path.relpath(driver, tree))], stdout=subprocess.DEVNULL)
    if a.as_image:
        # retail's jump relaxation needs the i386 image's `as`; cc1plus output is the same in either image
        with open(driver, 'w') as f:
            for path, _ in files:
                b = '%s/%s' % (MOUNT, os.path.relpath(path, tree)[:-4])
                f.write('[ -s %s.s ] && as --32 -o %s.o %s.s; rm -f %s.s\n' % (b, b, b, b))
        subprocess.run(['docker', 'run', '--rm', '--cpus', str(os.environ.get('CPUS', '2')), '--name', name + '-as',
                        '--platform', 'linux/amd64', '-v', '%s:%s' % (tree, MOUNT), a.as_image, 'bash',
                        '%s/%s' % (MOUNT, os.path.relpath(driver, tree))], stdout=subprocess.DEVNULL)
    os.remove(script)
    os.remove(driver)


def run_round(variants, tagged, src, tree, jobdir, targets, scorer, a):
    """variants: [(key, items)] against the tagged current text; returns {key: score or failure}"""
    rel = os.path.relpath(src, tree)
    files = []
    for key, items in variants:
        path = os.path.join(jobdir, 'v_%s.cpp' % re.sub(r'[^\w.+-]', '_', key)[:120])
        text = srcxf.render(srcxf.apply_tagged(tagged, items), '%s/%s' % (MOUNT, rel))
        open(path, 'w').write('\n'.join(text))
        files.append((path, src))
    compile_all(files, tree, a.cmd, a)
    res = {}
    for (key, items), (path, _) in zip(variants, files):
        o = path[:-4] + '.o'
        res[key] = scorer.score(o, targets, os.path.basename(src)) if os.path.exists(o) and os.path.getsize(o) else None
        if res[key] is None:
            err = open(path[:-4] + '.err').read()
            res[key] = dict(fail=next((l for l in err.split('\n') if 'error' in l), 'no object')[:160])
    return res


def fmt(key, s, base):
    if 'fail' in s:
        return '%-34s FAIL  %s' % (key[:34], s['fail'])
    lost = sorted(base['exact'] - s['exact']) if base else []
    gained = sorted(s['exact'] - base['exact']) if base else []
    tg = ' '.join('%s%d/%d' % ('=' if e else '', d, sz) for d, sz, e in s['targets'])
    extra = ''
    if gained:
        extra += ' +%d' % len(gained)
    if lost:
        extra += ' -%d(%s)' % (len(lost), ','.join(n[:40] for n in lost[:3]))
    return '%-34s %6d  %s%s' % (key[:34], s['total'], tg, extra)


def improving(res, base):
    out = []
    for k, s in res.items():
        if 'fail' in s or k == '0':
            continue
        if s['total'] < base['total'] and not (base['exact'] - s['exact']):
            out.append((s['total'], k))
    return [k for _, k in sorted(out)]


def one_round(tagged, src, targets, spec, scorer, tree, a, log, jobdir, base=None):
    """one sweep over the current text; returns (results, base score, {key: items})"""
    lines = srcxf.render(tagged)
    (head, ob, cb), items = srcxf.sites(lines, spec, a.families)
    singles = pick(items, a.max)
    if a.variants and base is None:
        singles = hand_variants(lines, head, cb, a.variants) + singles
    byfam = collections.OrderedDict()
    for it in singles:
        byfam.setdefault(srcxf.label(it).split(':')[0], []).append(it)
    variants = [('0', [])] + [(srcxf.label(it), [it]) for it in singles]
    for fam, its in byfam.items():
        u = union(its)
        if len(u) > 1:
            variants.append(('ALL.' + fam, u))
    for f in os.listdir(jobdir):
        if f.startswith('v_'):
            os.remove(os.path.join(jobdir, f))
    log('== %s %s (%s): lines %d-%d, %d sites, %d variants' % (os.path.basename(src), spec, ','.join(targets),
                                                               head + 1, cb + 1, len(items), len(variants)))
    res = run_round(variants, tagged, src, tree, jobdir, targets, scorer, a)
    base = res['0']
    if 'fail' in base:
        log('   baseline does not compile: %s' % base['fail'])
        return None, None, None
    log('   (unmodified copy: %d functions of the TU exact)' % len(base['exact']))
    order = sorted(res, key=lambda k: (('fail' in res[k]), res[k].get('total', 0), k != '0'))
    for k in order:
        log('   ' + fmt(k, res[k], base))
    lookup = dict(variants)
    imp = improving(res, base)
    if imp and not a.no_combine:
        stacked, cur, combos = [], [], []
        for k in imp:
            its = lookup[k]
            if any(srcxf.overlaps(i, c) for i in its for c in cur):
                continue
            cur = cur + list(its)
            stacked.append(k)
            if len(stacked) > 1:
                combos.append(('+'.join(stacked), list(cur)))
            if len(combos) >= 6:
                break
        if combos:
            res2 = run_round(combos, tagged, src, tree, jobdir, targets, scorer, a)
            log('   -- combined')
            for k in sorted(res2, key=lambda k: res2[k].get('total', 1e9)):
                log('   ' + fmt(k, res2[k], base))
            res.update(res2)
            lookup.update(dict(combos))
    return res, base, lookup


def run_job(src, targets, spec, scorer, tree, a, log):
    jobdir = os.path.join(a.out, '%s__%s' % (os.path.basename(src)[:-4], re.sub(r'\W', '_', spec)[-60:]))
    os.makedirs(jobdir, exist_ok=True)
    t0 = time.time()
    orig = open(src).read().split('\n')
    tagged = srcxf.tag(orig)
    first, path = None, []
    for rnd in range(a.iterate + 1):
        res, base, lookup = one_round(tagged, src, targets, spec, scorer, tree, a, log, jobdir, first)
        if res is None:
            return
        first = first or base
        best = min((k for k in res if 'fail' not in res[k]), key=lambda k: (res[k]['total'], -len(res[k]['exact'])))
        b = res[best]
        gained = len(b['exact'] - first['exact'])
        log('   best %s: %d -> %d diff lines%s (%.0f s)' % (best, first['total'], b['total'],
                                                           ', TU exact +%d' % gained if gained else '', time.time() - t0))
        better = best != '0' and b['total'] < base['total'] and not (first['exact'] - b['exact'])
        if not better:
            break
        tagged = srcxf.apply_tagged(tagged, lookup[best])
        path.append(best)
        if all(e for _, _, e in b['targets']):
            log('   WINNER %s' % ' / '.join(path))
            break
        if rnd < a.iterate:
            log('   -- round %d on top of %s' % (rnd + 2, ' / '.join(path)))
    if path:
        text = srcxf.render(tagged)
        open(os.path.join(jobdir, 'best.cpp'), 'w').write('\n'.join(text))
        rel = os.path.relpath(src, tree)
        diff = difflib.unified_diff([l + '\n' for l in orig], [l + '\n' for l in text], 'a/' + rel, 'b/' + rel)
        open(os.path.join(jobdir, 'best.diff'), 'w').writelines(diff)
        log('   best source: %s/best.diff (%s; line count %+d)' % (jobdir, ' / '.join(path), len(text) - len(orig)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('src', nargs='?')
    ap.add_argument('targets', nargs='?')
    ap.add_argument('spec', nargs='?')
    ap.add_argument('--list')
    ap.add_argument('--cmd', default=os.environ.get('SWEEP_CMD', DEF_CMD))
    ap.add_argument('--retail', default=os.environ.get('SWEEP_RETAIL', DEF_RETAIL))
    ap.add_argument('--map', action='append', default=[])
    ap.add_argument('--lane', default=os.environ.get('SWEEP_LANE', 'client'))
    ap.add_argument('--image', default=os.environ.get('IMAGE', 'registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0'))
    ap.add_argument('--as-image', default=os.environ.get('AS_IMAGE', 'registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0'),
                    help="image whose `as` assembles the compiler's .s output ('' = compile straight to .o)")
    ap.add_argument('-t', default='')
    ap.add_argument('--max', type=int, default=80)
    ap.add_argument('--out')
    ap.add_argument('--no-combine', action='store_true')
    ap.add_argument('--no-pch', action='store_true', help="don't precompile the TU's first header")
    ap.add_argument('--variants', help="hand-written VARIANTS file (xbgen format); '-t none' skips the transforms")
    ap.add_argument('--apply')
    ap.add_argument('--log')
    ap.add_argument('--iterate', type=int, default=0, help='apply the best improving variant and sweep again, N times')
    a = ap.parse_args()
    if not a.map and a.retail == DEF_RETAIL:
        a.map = [DEF_MAP]
    a.families = set(a.t.split(',')) - {''} or None
    jobs = []
    if a.list:
        for l in open(a.list):
            f = l.split()
            if f and not f[0].startswith('#'):
                jobs.append((f[0], f[1].split(','), f[2] if len(f) > 2 else f[1].split(',')[0]))
    else:
        jobs.append((a.src, a.targets.split(','), a.spec or a.targets.split(',')[0]))
    tree = tree_root(jobs[0][0])
    a.out = os.path.abspath(a.out or os.path.join(tree, 'obj_logs', 'sweep'))
    if not os.path.abspath(a.out).startswith(tree + '/'):
        raise SystemExit('--out must be inside the tree (it is mounted into the container)')
    if a.apply:
        src, _, spec = jobs[0]
        lines = open(src).read().split('\n')
        _, items = srcxf.sites(lines, spec, a.families)
        want = a.apply.split(',')
        chosen = [it for it in items if srcxf.label(it) in want]
        if len(chosen) != len(want):
            raise SystemExit('labels not found: %s' % (set(want) - {srcxf.label(i) for i in chosen}))
        out = srcxf.apply(lines, chosen, None)
        open(src, 'w').write('\n'.join(out))
        print('applied %d edits to %s (line count %+d: add #line where __LINE__ matters)' % (
            len(chosen), src, len(out) - len(lines)))
        return
    logf = open(a.log, 'a') if a.log else None

    def log(s):
        print(s, flush=True)
        if logf:
            logf.write(s + '\n')
            logf.flush()
    scorer = Scorer(a.retail, a.map, a.out)
    for src, targets, spec in jobs:
        src = os.path.abspath(os.path.join(tree, src) if not os.path.isabs(src) and not os.path.exists(src) else src)
        try:
            run_job(src, targets, spec, scorer, tree, a, log)
        except SystemExit as e:
            log('== %s %s: %s' % (os.path.basename(src), spec, e))


if __name__ == '__main__':
    main()
