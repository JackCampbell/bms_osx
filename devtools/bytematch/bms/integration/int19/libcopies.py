#!/usr/bin/env python3
"""Match every static library with rebuilt objects against every module that links it, int18 objects
against int19 objects with the same maps (report.py measures each library only once).
Adapted from int18/libcopies.py.

usage: libcopies.py <outdir> [jobs]     (from any directory; needs capstone + pyelftools)"""
import concurrent.futures, filecmp, glob, os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
LINUX = os.path.normpath(os.path.join(HERE, '..', '..', 'linux'))
sys.path.insert(0, LINUX); sys.path.insert(0, HERE)
import plan, report, compare_int18 as C  # noqa: E402
B = '/Volumes/Expansion/mac-ports/blackmesa-work'
SRC = os.path.normpath(os.path.join(HERE, '..', '..', '..', '..', '..'))
T = plan.Tree(SRC)


def changed(objd):
    """True when any int19 object of the library differs from int18's (or the set differs)."""
    a = {os.path.basename(p) for p in glob.glob('%s/int18/objs/%s/*.o' % (B, objd))}
    b = {os.path.basename(p) for p in glob.glob('%s/int19/objs/%s/*.o' % (B, objd))}
    return a != b or any(not filecmp.cmp('%s/int18/objs/%s/%s' % (B, objd, f), '%s/int19/objs/%s/%s' % (B, objd, f),
                                          shallow=False) for f in a)


jobs, skipped = [], 0
for m in plan.select(plan.read_modules(os.path.join(LINUX, 'modules.tsv'), want_all=True), []):
    p = T.project(m)
    nm = report.names_for(m)
    if not p or not nm:
        continue
    for lp in T.deps(p)[0]:
        objd = '%s_obj_int3-i3%s' % (lp['projdir'].replace('/', '_'), lp['objsuffix'])
        moddir = '%s_obj_int3-i3%s' % (p['projdir'].replace('/', '_'), p['objsuffix'])
        if not os.path.isdir('%s/int18/objs/%s' % (B, objd)) or not os.path.isdir('%s/int18/objs/%s' % (B, moddir)):
            continue  # module or library new in this round
        jobs.append((m['id'], '%s (%s)' % (lp['name'], lp['config']), nm, objd, moddir))
ch = {o: changed(o) for o in {j[3] for j in jobs}}
skipped = sum(1 for j in jobs if not ch[j[3]])
jobs = [j for j in jobs if ch[j[3]]]


def run(j):
    mid, lib, nm, objd, moddir = j
    out = {}
    for v in ('int18', 'int19'):
        md = os.path.join(B, v, 'objs', moddir)
        so = [os.path.join(md, f) for f in os.listdir(md) if f.endswith('.so')]
        od = os.path.join(B, v, 'objs', objd)
        d = os.path.join(sys.argv[1], v)
        os.makedirs(d, exist_ok=True)
        o = os.path.join(d, '%s__%s.json' % (mid, objd))
        cmd = [sys.executable, os.path.join(LINUX, 'fnmatch_named.py'), '--quiet', '--no-search', '--json', o]
        for x in nm[1]:
            cmd += ['--retail-map', x]
        cmd += ['--linked', so[0] if len(so) == 1 else 'none', nm[0], od]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode:
            return j, None, (r.stderr.strip().splitlines() or ['failed'])[-1]
        out[v] = o
    return j, out, None


tl = tg = 0
with concurrent.futures.ThreadPoolExecutor(int(sys.argv[2]) if len(sys.argv) > 2 else 6) as ex:
    for j, out, err in ex.map(run, jobs):
        mid, lib = j[0], j[1]
        if err:
            print('%-24s %-32s FAILED %s' % (mid, lib, err)); tl += 1; continue
        o, n = C.load(out['int18']), C.load(out['int19'])
        lost, ren, gained, al = C.compare(o, n)
        tl += len(lost); tg += len(gained)
        print('%-24s %-32s exact %5d -> %5d  +%d / -%d (addresses lost %d)' % (
            mid, lib, C.totals(o)['exact'], C.totals(n)['exact'], len(gained), len(lost), len(al)))
        for r, st in lost:
            print('    LOST', r['size'], r['obj'], r['retail'], r['name'], st)
        for r in gained:
            print('    GAIN', r['size'], r['obj'], r['retail'], r['name'])
print('TOTAL %d module/library pairs with changed objects (%d unchanged skipped): gained %d, lost %d' % (
    len(jobs), skipped, tg, tl))
