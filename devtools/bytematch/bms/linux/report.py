#!/usr/bin/env python3
"""Whole-tree Linux match report for a build_tree.sh variant.

usage: report.py <variant> [id ...] [--jobs N] [--no-match] [--out FILE]

Without ids: matches every module with a named retail counterpart and every static library,
compares each linked module's section layout with retail, and writes
devtools/bytematch/bms/reports/linux.md (plus $OUT/<variant>/report.json).
With ids (lane mode): only those modules (and no static-library rows); prints the rows and
writes nothing but the per-module result JSON in $OUT/<variant>/res/.

Names: *_srv modules use their own .symtab. Stripped modules use project maps in ../maps or
the symbol survey in symbols/out/26713286/ (see modules.tsv). Modules with neither are only
build- and layout-checked. Each static library is matched once, inside the first module that
links it (srv modules first, so tier1 is measured in engine_srv as in the pilot).

Exact means fnmatch_named.py's default metric: masked bytes, call/data targets and literals all equal
retail's; module jobs match the COMDAT copy the module's own link kept. Env FNMATCH_FLAGS passes extra
matcher flags, for diagnostics only (e.g. "--no-check-literals --no-check-targets").
"""
import argparse, collections, concurrent.futures, datetime, json, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import failures  # noqa: E402
import fnmatch_named  # noqa: E402
import layout  # noqa: E402
import plan  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
HIGH = 0.9   # symbol survey's high tier
HOST_ORDER = ['engine_srv', 'dedicated_srv', 'materialsystem_srv', 'vphysics_srv', 'studiorender_srv',
              'datacache_srv', 'replay_srv', 'soundemittersystem_srv', 'scenefilecache_srv',
              'shaderapiempty_srv', 'libvstdlib_srv', 'server_srv']


def objdir(src, p, var):
    return os.path.join(src, p['projdir'], 'obj_%s%s' % (var, p['objsuffix']))


def names_for(m):
    """(retail path, [map files], label) or None when the module has no named retail functions."""
    retail = os.path.join(RETAIL, m['retail'])
    if not os.path.exists(retail):
        return None
    if m['map'] == 'symtab':
        supplemental = os.path.normpath(os.path.join(HERE, '../../../..', m['projdir'], 'retail.lnx.map'))
        return retail, [supplemental] if os.path.isfile(supplemental) else [], '.symtab'
    if m['makefile'].endswith('_srv.mak') or '_srv_' in m['makefile']:
        return retail, [], '.symtab'
    if m['map'] not in ('', '-'):
        # Project-local maps for stripped modules the external survey skipped.
        local = os.path.normpath(os.path.join(HERE, '..', 'maps', m['map'] + '.lnx.map'))
        if os.path.isfile(local):
            return retail, [local] + extra_maps(m['map']), 'map'
        for ext in ('.lnx.map' + os.environ.get('BMS_MAP_TAG', '.r3g'), '.lnx.map.r3f', '.lnx.map.r3e', '.lnx.map.r3d', '.lnx.map.r3c', '.lnx.map.r3b', '.lnx.map.r3', '.lnx.map', '.lnx.retail.map'):   # .lnx.map carries confidence; .r3* = round 3 (+ corrections); BMS_MAP_TAG=.r3f/.r3e/.r3d/.r3c/.r3b for comparable numbers
            mp = os.path.join(MAPS, m['map'] + ext)
            if os.path.exists(mp):
                return retail, [mp] + extra_maps(m['map']), 'map'
    return None


def extra_maps(name):
    """Supplemental rows kept in the tree on top of the survey map: ../maps/<module>.lnx.extra.map
    (integration requests) and <module>.lnx.libs.extra.map (bms-r3-libs).
    BMS_EXTRA_MAPS=0 leaves them out (numbers comparable with integration 9).
    BMS_EXTRA_MAPS_DIR takes them from another directory, such as an earlier revision's maps, to
    compare two builds on the same names."""
    if os.environ.get('BMS_EXTRA_MAPS', '1') == '0':
        return []
    maps = os.environ.get('BMS_EXTRA_MAPS_DIR') or os.path.join(HERE, '..', 'maps')
    ps = [os.path.normpath(os.path.join(maps, name + s)) for s in ('.lnx.extra.map', '.lnx.libs.extra.map')]
    return [p for p in ps if os.path.exists(p)]


def build_status(src, var, p, logdir):
    """Expected TUs, objects present, failed objects from the project's last make log."""
    want = {os.path.splitext(os.path.basename(s))[0] + '.o' for s in p['sources']}
    od = objdir(src, p, var)
    have = {f for f in os.listdir(od)} if os.path.isdir(od) else set()
    suffix = '_nopic' if p['objsuffix'] == '_nopic' else ''
    log = os.path.join(logdir, '%s__%s%s.log' % (p['projdir'].replace('/', '_'), p['makefile'][:-4], suffix))
    failed = set()
    if os.path.exists(log):
        for line in open(log, errors='replace'):
            m = failures.FAILOBJ.match(line)
            if m:
                failed.add(os.path.basename(m.group(1)))
    return dict(tus=len(want), objs=len(want & have), failed=sorted(failed & want), log=log)


def run_match(job, py, resdir):
    out = os.path.join(resdir, job['key'] + '.json')
    cmd = [py, os.path.join(HERE, 'fnmatch_named.py'), '--quiet', '--no-search', '--json', out]
    cmd += os.environ.get('FNMATCH_FLAGS', '').split()
    for m in job['maps']:
        cmd += ['--retail-map', m]
    linked = [os.path.join(d, f) for d in job['objdirs'] if os.path.isdir(d) for f in os.listdir(d) if f.endswith('.so')]
    cmd += ['--linked', linked[0] if job['kind'] == 'module' and len(linked) == 1 else 'none']
    cmd += [job['retail']] + job['objdirs']
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        return job, None, r.stderr.strip().splitlines()[-1:] or ['failed']
    return job, out, None


def summarize(path, retail_named):
    rows = json.load(open(path))
    s = counts(rows)
    s['retail_named'] = retail_named
    # C1/C2 and D1/D2 aliases often share one body. Count it once on both sides.
    s['retail_paired'] = len({r['retail'] for r in rows if r['retail']})
    s['high'] = counts([r for r in rows if r.get('conf') is not None and r['conf'] >= HIGH])
    return s


def counts(rows):
    named = [r for r in rows if r['status'] != 'unnamed']
    ex = [r for r in named if r['status'] == 'exact']
    per = collections.defaultdict(lambda: [0, 0])
    for r in named:
        per[r['obj']][0] += 1
        per[r['obj']][1] += r['status'] == 'exact'
    cls = collections.Counter((r['cls'] or '').replace('sizediff_', '') for r in named if r['status'] != 'exact')
    return dict(funcs=len(rows), named=len(named), exact=len(ex),
                bytes=sum(r['size'] for r in named), exact_bytes=sum(r['size'] for r in ex),
                tus_full=sum(1 for v in per.values() if v[0] == v[1]), tus_named=len(per),
                same_ops=cls['same_ops'], near=cls['near'], different=cls['different'],
                wrong_target=cls['wrong_target'], wrong_literal=cls['wrong_literal'])


def retail_named_count(retail, maps):
    """Distinct named retail entry addresses available for pairing."""
    R = fnmatch_named.load_retail(retail, maps)
    return len({addr for lst in R['names'].values() for addr, _ in lst})


def pct(a, b):
    return 100.0 * a / b if b else 0.0


def fmt_row(label, s, extra='', coverage=True):
    row = '| %s | %s | %d | %d | %.1f | %.1f | %d/%d |' % (
        label, extra, s['named'], s['exact'], pct(s['exact'], s['named']), pct(s['exact_bytes'], s['bytes']),
        s['tus_full'], s['tus_named'])
    if coverage:
        row += ' %s |' % ('%.1f' % pct(s['retail_paired'], s['retail_named']) if s.get('retail_named') else '-')
        h = s.get('high')
        row += (' %d | %.1f | %.1f |' % (h['named'], pct(h['exact'], h['named']), pct(h['exact_bytes'], h['bytes']))
                if extra == 'map' and h else ' - | - | - |')
    return row


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('variant')
    ap.add_argument('ids', nargs='*')
    ap.add_argument('--game-only', action='store_true',
                    help='measure the playable modules only, without static archive jobs')
    ap.add_argument('--src', default=os.path.abspath(os.path.join(HERE, '../../../..')))
    ap.add_argument('--jobs', type=int, default=int(os.environ.get('JOBS', 4)))
    ap.add_argument('--no-match', action='store_true', help='build status and layout only')
    ap.add_argument('--out', help='markdown output (default devtools/bytematch/bms/reports/linux.md)')
    ap.add_argument('--smoke', choices=['all', 'each'], default=os.environ.get('SMOKE') and
                    ('each' if os.environ['SMOKE'] == 'each' else 'all'),
                    help='headless dedicated-server run (smoke/smoke.sh) with our linked _srv modules: '
                         'all = one run with every one swapped in, each = also one run per module '
                         '(env SMOKE=1|each; SMOKE_MODULES restricts the ids)')
    a = ap.parse_args()
    if a.game_only:
        if a.ids:
            ap.error('--game-only cannot be combined with explicit module IDs')
        a.ids = plan.GAME_MODULES
    var, src = a.variant, a.src
    V = os.path.join(os.environ.get('OUT', os.path.join(src, 'obj_bms')), var)
    resdir = os.path.join(V, 'res')
    os.makedirs(resdir, exist_ok=True)
    mods = plan.read_modules(os.path.join(HERE, 'modules.tsv'), want_all=True)
    sel = plan.select(mods, a.ids)
    lane = bool(a.ids)
    T = plan.Tree(src)
    py = sys.executable

    # Jobs: modules, then each static library once in its preferred host.
    jobs, status, layouts = [], {}, {}
    rank = {mid: i for i, mid in enumerate(HOST_ORDER)}
    hosts = sorted(sel, key=lambda m: (rank.get(m['id'], len(rank)), names_for(m) is None))
    seen_libs = set()
    for m in sel:
        p = T.project(m)
        if p is None:
            sys.exit('%s: makefile missing; run gen_makefiles.sh' % m['id'])
        status[m['id']] = build_status(src, var, p, os.path.join(V, 'logs'))
        out = os.path.normpath(os.path.join('/workspace/src', p['projdir'], p['gameoutput'] or p['output']))
        ours = out.replace('/workspace/game', os.path.join(V, 'game'), 1)
        layouts[m['id']] = layout.compare(ours, os.path.join(RETAIL, m['retail'])) if os.path.exists(ours) else None
        nm = names_for(m)
        if nm:
            jobs.append(dict(key=m['id'], kind='module', id=m['id'], retail=nm[0], maps=nm[1], names=nm[2],
                             objdirs=[objdir(src, p, var)]))
    if not lane:
        for m in hosts:
            nm = names_for(m)
            if not nm or m['id'] in plan.NONPIC:
                # The static-library table measures the regular PIC copies once.
                continue
            for lp in T.deps(T.project(m))[0]:
                k = (lp['projdir'], lp['makefile'])
                if k in seen_libs:
                    continue
                seen_libs.add(k)
                status['lib:%s/%s' % k] = build_status(src, var, lp, os.path.join(V, 'logs'))
                jobs.append(dict(key='lib_%s_%s' % (lp['name'], lp['config']), kind='lib',
                                 id='%s (%s)' % (lp['name'], lp['config']), host=m['id'], retail=nm[0],
                                 maps=nm[1], names=nm[2], objdirs=[objdir(src, lp, var)]))
        # libs also used only by modules without names: build status only
        for m in sel:
            for lp in T.deps(T.project(m))[0]:
                k = 'lib:%s/%s' % (lp['projdir'], lp['makefile'])
                status.setdefault(k, build_status(src, var, lp, os.path.join(V, 'logs')))
                if m['id'] in plan.NONPIC:
                    private = dict(lp, objsuffix='_nopic')
                    status[k + ' (non-PIC)'] = build_status(src, var, private, os.path.join(V, 'logs'))

    results = {}
    if not a.no_match:
        jobs = [j for j in jobs if any(os.path.isdir(d) and os.listdir(d) for d in j['objdirs'])]
        retail_counts = {}
        with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as ex:
            futs = [ex.submit(run_match, j, py, resdir) for j in jobs]
            for f in concurrent.futures.as_completed(futs):
                job, path, err = f.result()
                if err:
                    print('match failed: %s: %s' % (job['key'], err[0]), file=sys.stderr)
                    continue
                ck = (job['retail'], tuple(job['maps']))
                if ck not in retail_counts:
                    retail_counts[ck] = retail_named_count(job['retail'], job['maps'])
                results[job['key']] = dict(job=job, **summarize(path, retail_counts[ck] if job['kind'] == 'module' else 0))

    smoke = run_smoke(src, V, sel, layouts, a.smoke) if a.smoke else []

    if lane:
        for t in smoke:
            print('smoke %s (%s): %s%s' % (t['tag'], ' '.join(t['files']), t['verdict'],
                                            (' - ' + t['failure']) if t.get('failure') else ''))
        for m in sel:
            st, r, lo = status[m['id']], results.get(m['id']), layouts[m['id']]
            print('%s: %d/%d TUs compiled, %d failed%s' % (m['id'], st['objs'], st['tus'], len(st['failed']),
                  (' (%s)' % ' '.join(st['failed'][:8])) if st['failed'] else ''))
            if r:
                print('  match (%s): %d named, %d exact (%.1f%%), bytes %.1f%%, full TUs %d/%d; '
                      'misses same_ops %d near %d different %d wrong_target %d wrong_literal %d' % (
                          r['job']['names'], r['named'], r['exact'], pct(r['exact'], r['named']),
                          pct(r['exact_bytes'], r['bytes']), r['tus_full'], r['tus_named'],
                          r['same_ops'], r['near'], r['different'], r['wrong_target'], r['wrong_literal']))
                h = r['high']
                if r['job']['names'] == 'map':
                    print('  high-confidence names (>= %.1f): %d named, %d exact (%.1f%%), bytes %.1f%%' % (
                        HIGH, h['named'], h['exact'], pct(h['exact'], h['named']), pct(h['exact_bytes'], h['bytes'])))
            if lo:
                print('  layout: ' + layout.oneline(lo))
            else:
                print('  layout: not linked')
        return

    md = write_md(var, src, sel, T, status, results, layouts, smoke)
    path = a.out or os.path.join(HERE, '..', 'reports', 'linux.md')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w').write(md)
    json.dump(dict(status=status, results={k: {kk: vv for kk, vv in v.items() if kk != 'job'} for k, v in results.items()},
                   layouts=layouts, smoke=smoke), open(os.path.join(V, 'report.json'), 'w'), indent=1)
    print('wrote %s' % os.path.normpath(path))


def run_smoke(src, V, sel, layouts, mode):
    """Run smoke/smoke.sh with linked _srv modules (and srcds_linux) swapped into the retail
    dedicated server. Returns one dict per run: tag, files, verdict, failure, out."""
    script = os.path.join(src, 'devtools', 'bytematch', 'bms', 'smoke', 'smoke.sh')
    if not os.path.exists(script):
        return [dict(tag='-', files=[], verdict='not run', failure='smoke harness missing: ' + script)]
    only = set(os.environ.get('SMOKE_MODULES', '').split())
    mods = [m for m in sel if layouts.get(m['id']) and (m['id'].endswith('_srv') or m['id'] == 'srcds_linux')
            and (not only or m['id'] in only)]
    runs = [('all', mods)] + ([(m['id'], [m]) for m in mods] if mode == 'each' else [])
    out = []
    for tag, ms in runs:
        if not ms:
            continue
        d = os.path.join(V, 'smoke', 'override-' + tag)
        rundir = os.path.join(V, 'smoke', 'run-' + tag)
        shutil.rmtree(d, ignore_errors=True)
        shutil.rmtree(rundir, ignore_errors=True)
        os.makedirs(d)
        for m in ms:
            shutil.copy2(layouts[m['id']]['ours'], os.path.join(d, os.path.basename(m['retail'])))
        files = sorted(os.listdir(d))
        print('smoke %s: %s' % (tag, ' '.join(files)), file=sys.stderr)
        subprocess.run(['sh', script, '--override', d, '--out', rundir], capture_output=True, text=True)
        res = os.path.join(rundir, 'result.json')
        if os.path.exists(res):
            r = json.load(open(res))
            out.append(dict(tag=tag, files=files, verdict=r.get('verdict', '?'), failure=r.get('failure'), out=rundir))
        else:
            out.append(dict(tag=tag, files=files, verdict='no result', failure=None, out=rundir))
    return out


def git(src, *args):
    try:
        return subprocess.run(['git', '-C', src] + list(args), capture_output=True, text=True).stdout.strip()
    except OSError:
        return ''


def write_md(var, src, sel, T, status, results, layouts, smoke=()):
    L = []
    mods = [r for k, r in results.items() if r['job']['kind'] == 'module']
    libs = [r for k, r in results.items() if r['job']['kind'] == 'lib']
    srv = [r for r in mods if r['job']['names'] == '.symtab']

    def tot(rs):
        t = collections.Counter()
        for r in rs:
            for k in ('named', 'exact', 'bytes', 'exact_bytes', 'tus_full', 'tus_named'):
                t[k] += r[k]
        return t
    ts, tl = tot(srv), tot(libs)
    tall = ts + tl
    nbuilt = sum(1 for m in sel if status[m['id']]['objs'] == status[m['id']]['tus'] and not status[m['id']]['failed'])
    nlinked = sum(1 for m in sel if layouts.get(m['id']))
    nfail = sum(len(s['failed']) for s in status.values())
    ntus = sum(s['tus'] for s in status.values())
    L.append('# Linux whole-tree match report: variant `%s`' % var)
    L.append('')
    L.append('Generated by `devtools/bytematch/bms/linux/tree_report.sh %s` on %s from commit `%s`%s. '
             'Retail: Black Mesa build 26713286 (depot 362892). Regenerate after merging lanes.' % (
                 var, datetime.date.today().isoformat(), git(src, 'rev-parse', '--short', 'HEAD'),
                 ' (with uncommitted changes)' if git(src, 'status', '--porcelain', '--untracked-files=no') else ''))
    L.append('')
    L.append('## Bottom line')
    L.append('')
    L.append('- Build: %d of %d modules compile every TU; %d failed TUs over %d projects (%d TUs); %d modules linked.' % (
        nbuilt, len(sel), nfail, len(status), ntus, nlinked))
    other = sorted(r['job']['id'] for r in srv if not (r['job']['id'].endswith('_srv') or r['job']['id'] == 'srcds_linux'))
    L.append('- Named functions, `_srv` modules%s (own objects) plus static libraries (each once): %d of %d exact '
             '(**%.1f%%**), bytes **%.1f%%**, fully matching TUs %d of %d.' % (
                 ''.join(' and `%s`' % x for x in other), tall['exact'], tall['named'], pct(tall['exact'], tall['named']),
                 pct(tall['exact_bytes'], tall['bytes']), tall['tus_full'], tall['tus_named']))
    L.append('- Stripped modules are paired through the symbol survey\'s name maps; their rows are listed '
             'separately and not added to the totals (they repeat the `_srv` twins\' code).')
    extra = sorted({os.path.basename(p) for r in mods for p in r['job']['maps'] if p.endswith('.extra.map')})
    if extra:
        L.append('- Supplemental name rows from `devtools/bytematch/bms/maps/` are applied on top of the survey maps: '
                 '%s (`BMS_EXTRA_MAPS=0` leaves them out).' % ', '.join('`%s`' % x for x in extra))
    L.append('')
    L.append('## Function match by module')
    L.append('')
    L.append('Own objects only (static libraries are in the next table). "Coverage" counts distinct paired retail '
             'addresses among named bodies, including only mapped functions for stripped builds. '
             '`map` rows use the survey or the project maps in `devtools/bytematch/bms/maps/`. '
             'The high-conf columns restrict them to '
             'names with confidence >= %.1f (the survey\'s high tier; lower tiers are heuristic hints). '
             'Exact: relocation-masked bytes equal, every call/data target the same symbol and offset, and every '
             'string literal and constant the same (`fnmatch_named.py` defaults%s).' % (
                 HIGH, ', run with FNMATCH_FLAGS=`%s`' % os.environ['FNMATCH_FLAGS']
                 if os.environ.get('FNMATCH_FLAGS') else ''))
    L.append('')
    L.append('| module | names | named fns | exact | fn % | bytes % | full TUs | coverage % | '
             'high-conf fns | high fn % | high bytes % |')
    L.append('|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
    order = {m['id']: i for i, m in enumerate(sel)}
    for r in sorted(mods, key=lambda r: (r['job']['names'] != '.symtab', order.get(r['job']['id'], 0))):
        L.append(fmt_row('`%s`' % r['job']['id'], r, r['job']['names']))
    L.append('')
    L.append('## Static libraries')
    L.append('')
    L.append('| library | host module | named fns | exact | fn % | bytes % | full TUs |')
    L.append('|---|---|---:|---:|---:|---:|---:|')
    for r in sorted(libs, key=lambda r: r['job']['id']):
        L.append(fmt_row('`%s`' % r['job']['id'], r, '`%s`' % r['job']['host'], coverage=False))
    L.append('')
    L.append('## Build status')
    L.append('')
    L.append('| project | TUs | compiled | failed |')
    L.append('|---|---:|---:|---|')
    for k in sorted(status, key=lambda k: (not k.startswith('lib:'), k)):
        s = status[k]
        if s['failed'] or s['objs'] != s['tus']:
            L.append('| `%s` | %d | %d | %s |' % (k, s['tus'], s['objs'], ' '.join(s['failed']) or '(not built)'))
    if all(not s['failed'] and s['objs'] == s['tus'] for s in status.values()):
        L.append('| all %d projects | %d | %d | none |' % (len(status), ntus, ntus))
    L.append('')
    L.append('## Linked modules vs retail')
    L.append('')
    L.append('Our installed module (`$OUT/%s/game/...`, after gendbg.sh and strip 2.22) against the retail file. '
             'Sizes in bytes, ours/retail.' % var)
    L.append('')
    L.append(layout.md_header())
    for m in sel:
        lo = layouts.get(m['id'])
        if lo:
            L.append(layout.md_row(m['id'], lo))
    missing = [m['id'] for m in sel if not layouts.get(m['id'])]
    if missing:
        L.append('')
        L.append('Not linked: %s.' % ', '.join('`%s`' % x for x in missing))
    L.append('')
    L.append('### Layout details')
    L.append('')
    for m in sel:
        lo = layouts.get(m['id'])
        if lo:
            d = layout.md_details(m['id'], lo)
            if d:
                L.extend(d)
    if smoke:
        L.append('')
        L.append('## Runtime smoke test')
        L.append('')
        L.append('`devtools/bytematch/bms/smoke/smoke.sh --override` (headless retail dedicated server, '
                 'scout container) with our linked modules swapped in.')
        L.append('')
        L.append('| run | swapped files | verdict | first failure |')
        L.append('|---|---|---|---|')
        for t in smoke:
            L.append('| %s | %s | %s | %s |' % (t['tag'], ' '.join('`%s`' % f for f in t['files']), t['verdict'],
                                              (t.get('failure') or '').replace('|', '\\|')[:300]))
        L.append('')
    L.append('')
    return '\n'.join(L)


if __name__ == '__main__':
    main()
