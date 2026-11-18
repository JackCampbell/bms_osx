#!/usr/bin/env python3
"""Build the per-module source manifest for the Black Mesa `_srv` engine/library modules.

For each module: map every `_srv` function to a source file (assign.py), recover the object link order,
classify each file against the 2018 leak, port addresses to the stripped twin with the symbol survey's
maps, and write

  <module>.manifest.json   objects in link order with ordered functions, classification and evidence
  link/<module>.txt        link-order source list (makefile style), archives with pulled members
and SUMMARY.md / summary.json (files, functions, bytes per class).

usage: manifest.py [module ...]
"""
import collections, csv, glob, json, os, re, sys
import cfg, elfmod, leakdb
from assign import RF, assign
from names import cls

LANE_RES = '/Volumes/Storage/sco/bms-survey/linux-scratch/res'


def lane_status(mod):
    """retail srv addr -> (status, cls) from the Linux lane's fnmatch_named r3 results (leak, same toolchain)."""
    srvname = os.path.basename(cfg.srv_path(mod))[:-3].replace('lib', '', 1) if mod in ('tier0', 'vstdlib') \
        else mod
    out = {}
    files = []
    for f in sorted(glob.glob(f'{LANE_RES}/r3_*.json')):
        b = os.path.basename(f)[3:-5]
        if 'sdk' in b:
            continue
        if b in (mod, f'{mod}_srv', srvname) or b.endswith(f'_in_{mod}'):
            files.append(f)
    for f in files:
        for r in json.load(open(f)):
            if r.get('retail') and r.get('found', True):
                a = int(r['retail'], 16)
                st = 'exact' if r['status'] == 'exact' else (r.get('cls') or r['status'])
                if a not in out or st == 'exact':
                    out[a] = st
    return out, [os.path.basename(f) for f in files]


def twin_map(mod, srv):
    """srv addr -> twin addr from the symbol survey's <module>.lnx.csv (srv-twin / srv-twin-order rows)."""
    p = f'{cfg.SYMBOLS_OUT}/{mod}.lnx.csv'
    if not os.path.exists(p):
        return {}, None
    byname = collections.defaultdict(list)
    for a, f in srv.funcs.items():
        for n in f.names:
            byname[n].append(a)
    srvbase = os.path.basename(cfg.srv_path(mod))
    out = {}
    rows = list(csv.DictReader(open(p)))
    for r in rows:
        if not r['name'] or not r['method'].startswith('srv-'):
            continue
        ta = int(r['address'], 16)
        m = re.search(re.escape(srvbase) + r' 0x([0-9a-f]+)', r['evidence'])
        if m and int(m.group(1), 16) in srv.funcs:
            out[int(m.group(1), 16)] = ta
            continue
        c = byname.get(r['name'], [])
        if len(c) == 1:
            out[c[0]] = ta
    # ambiguous names: in-order fill between mapped neighbours
    return out, dict(path=p, mtime=os.path.getmtime(p), rows=len(rows))


def classify(tu, fs, db, lane_known):
    """-> (class, stats)"""
    own_ext = {mg for mg, q, d, f, l1, l2, fl in tu.own if mg and not set(fl) & set('sti')}
    own_all = {mg for mg, q, d, f, l1, l2, fl in tu.own if mg}
    present = {elfmod.strip_suffix(n) for f in fs for n in (f.aliases or [f.name]) if n}
    unknown = [f for f in fs if f.name and f.kind is None and f.leakdef is None and not f.name.startswith('_GLOBAL__sub_I')]
    # instances of templates (header code, libstdc++) the leak file does not instantiate: header drift
    tinst = [f for f in unknown if '<' in (f.dem or '').split('(')[0] or (f.q or '').startswith(('std::', '__gnu_cxx::'))]
    extra = [f for f in unknown if f not in tinst]
    sig = [f for f in fs if f.leakdef == 'qualname']
    missing_ext = sorted(own_ext - present)
    lane = [f.lane for f in fs if f.lane]
    exact = sum(1 for s in lane if s == 'exact')
    st = dict(functions=len(fs), bytes=sum(f.size for f in fs), leak_defs=len(own_all), leak_ext_defs=len(own_ext),
              found=len(own_all & present), extra=len(extra), extra_bytes=sum(f.size for f in extra),
              extra_template_instances=len(tinst),
              signature_changed=len(sig), missing_external=len(missing_ext),
              lane_compared=len(lane), lane_exact=exact)
    if missing_ext:
        st['missing_external_names'] = missing_ext[:40]
    if tu.third:
        return 'third-party', st
    if tu.new:
        return ('crowbar-added-file' if tu.origin == 'added' else 'crowbar-new'), st
    if not fs:
        if tu.origin.startswith('lib:'):
            return 'not-linked', st
        return ('removed' if own_ext else 'empty'), st
    if extra or sig or missing_ext:
        return 'modified', st
    if lane_known and lane and exact == len(lane) and len(lane) >= 0.9 * len(fs):
        return 'leak-unchanged', st
    return 'leak-unchanged-candidate', st


def build(mod):
    db = leakdb.DB(mod, 'srv')
    srv = elfmod.Module(cfg.srv_path(mod))
    funcs = [RF(a, srv.funcs[a].size, srv.funcs[a].name, srv.funcs[a].dem) for a in srv.starts]
    for f in funcs:
        f.aliases = srv.funcs[f.addr].names
    refs = srv.string_refs(srv.source_strings())
    tus = assign(funcs, db, refs)
    lane, lane_files = lane_status(mod)
    for f in funcs:
        f.lane = lane.get(f.addr)
    tmap, tinfo = twin_map(mod, srv)
    for f in funcs:
        f.twin = tmap.get(f.addr)
    if tinfo:
        twin = elfmod.Module(cfg.twin_path(mod))
        mapped = set(tmap.values())
        tinfo.update(twin_functions=len(twin.funcs), twin_bytes=sum(f.size for f in twin.funcs.values()),
                     twin_mapped_functions=sum(1 for a in twin.funcs if a in mapped),
                     twin_mapped_bytes=sum(f.size for a, f in twin.funcs.items() if a in mapped))
    by_tu = collections.defaultdict(list)
    for f in funcs:
        by_tu[f.tu].append(f)
    # object order: by first main-block function, then startup position, then rank
    def okey(t):
        fs = by_tu.get(t.idx, [])
        mains = [f.addr for f in fs if f.block == 'main']
        ss = [f.addr for f in fs if f.block == 'startup']
        return (0, min(mains)) if mains else ((1, min(ss)) if ss else (2, t.rank))
    placed = [t for t in tus if by_tu.get(t.idx)]
    placed.sort(key=okey)
    # place startup-only and unplaced objects by rank between placed ones
    final = []
    for t in sorted(placed, key=okey):
        final.append(t)
    objs = []
    cls_totals = collections.defaultdict(lambda: dict(files=0, functions=0, bytes=0))
    for t in final + [t for t in tus if not by_tu.get(t.idx)]:
        fs = by_tu.get(t.idx, [])
        c, st = classify(t, fs, db, bool(lane))
        rng = {}
        for blk in ('pre', 'startup', 'main'):
            b = [f for f in fs if f.block == blk]
            if b:
                rng[blk] = [hex(min(f.addr for f in b)), hex(max(f.addr + f.size for f in b))]
        classes = []
        for f in fs:
            if f.c and f.c not in classes:
                classes.append(f.c)
        o = dict(path=t.path, origin=t.origin, cls=c, new=t.new, basis=t.basis, third_party=t.third,
                 vpc_rank=None if t.new else t.idx, ranges=rng, stats=st, classes=classes[:60] if t.new else None,
                 functions=[fn_row(f) for f in fs])
        objs.append(o)
        if fs or c in ('removed', 'not-linked'):
            ct = cls_totals[c]
            ct['files'] += 1
            ct['functions'] += len(fs)
            ct['bytes'] += st['bytes']
    loose = by_tu.get(None, [])
    tool = [f for f in loose if f.kind == 'toolchain']
    unres = [f for f in loose if f.kind != 'toolchain']
    cls_totals['toolchain (crt/libgcc)'] = dict(files=0, functions=len(tool), bytes=sum(f.size for f in tool))
    cls_totals['unassigned'] = dict(files=0, functions=len(unres), bytes=sum(f.size for f in unres))
    ev = collections.Counter(f.ev or 'none' for f in funcs)
    evb = collections.Counter()
    for f in funcs:
        evb[f.ev or 'none'] += f.size
    leakdef = collections.Counter(f.leakdef or ('toolchain' if f.kind == 'toolchain' else 'none') for f in funcs)
    out = dict(
        module=mod, build=cfg.BUILD, srv=cfg.srv_path(mod), twin=cfg.twin_path(mod),
        source='pristine 2018 leak (' + cfg.LEAK_PRISTINE + '), VPC linux32 /dedicated makefile ' +
               db.project['mak'],
        defines=db.project['defines'], libs=db.project['libs'],
        lane_results=lane_files, twin_map=tinfo,
        totals=dict(functions=len(funcs), bytes=sum(f.size for f in funcs),
                    named=sum(1 for f in funcs if f.name), twin_mapped=sum(1 for f in funcs if f.twin)),
        evidence=dict(ev), evidence_bytes=dict(evb), leak_definition=dict(leakdef),
        classes=cls_totals, objects=objs,
        unassigned=[fn_row(f) for f in unres], toolchain=[fn_row(f) for f in tool],
        vpc_order_check=vpc_order_check(final, by_tu))
    return out


def fn_row(f):
    r = dict(srv=hex(f.addr), size=f.size, name=f.name, dem=f.dem, ev=f.ev, conf=round(f.conf, 2), block=f.block)
    if f.twin is not None:
        r['twin'] = hex(f.twin)
    if f.lane:
        r['lane'] = f.lane
    if f.leakdef:
        r['leak'] = f.leakdef
    if f.hdr:
        r['hdr'] = f.hdr
    if f.kind:
        r['kind'] = f.kind
    if f.note:
        r['note'] = f.note.strip()
    if f.files:
        r['files'] = f.files
    if f.alt:
        r['alt'] = f'{f.alt[1]}: {f.alt[0]}'
    return r


def vpc_order_check(final, by_tu):
    """Longest increasing subsequence of VPC ranks along the retail order of leak objects."""
    import bisect
    seq = [t.rank for t in final if not t.new and t.origin == 'module' and any(f.block == 'main' for f in by_tu[t.idx])]
    tails = []
    for x in seq:
        i = bisect.bisect_left(tails, x)
        tails[i:i + 1] = [x]
    return dict(objects=len(seq), in_vpc_order=len(tails))


ROW = ['srv', 'size', 'name', 'ev', 'conf', 'twin', 'lane', 'leak', 'info']


def compact(m):
    """Repo copy: function rows as arrays (see `row_fields`), demangled names dropped, third-party archive
    members summarised. The full manifest goes to the scratch directory."""
    def row(r):
        info = {k: r[k] for k in ('hdr', 'kind', 'note', 'files', 'alt', 'block') if r.get(k) and
                not (k == 'block' and r[k] == 'main')}
        return [r['srv'], r['size'], r['name'], r['ev'], r['conf'], r.get('twin'), r.get('lane'), r.get('leak'),
                info or None]
    c = {k: v for k, v in m.items() if k not in ('objects', 'unassigned', 'toolchain')}
    c['row_fields'] = ROW
    c['objects'] = []
    for o in m['objects']:
        o2 = {k: v for k, v in o.items() if k != 'functions'}
        if o['path'] is None and o['third_party']:
            o2['functions'] = None
        else:
            o2['functions'] = [row(r) for r in o['functions']]
        c['objects'].append(o2)
    c['unassigned'] = [row(r) for r in m['unassigned']]
    c['toolchain'] = [row(r) for r in m['toolchain']]
    return c


def write(mod, m):
    os.makedirs(os.path.join(cfg.OUT, 'link'), exist_ok=True)
    with open(cfg.scratch('manifests', f'{mod}.manifest.full.json'), 'w') as fp:
        json.dump(m, fp, separators=(',', ':'))
    with open(os.path.join(cfg.OUT, f'{mod}.manifest.json'), 'w') as fp:
        json.dump(compact(m), fp, separators=(',', ':'))
    with open(os.path.join(cfg.OUT, 'link', f'{mod}.txt'), 'w') as fp:
        fp.write(f'# {mod}: objects in retail link order ({os.path.basename(m["srv"])}, build {m["build"]})\n')
        fp.write('# columns: path  class  functions  bytes  main-range  [basis]\n')
        cur = None
        for o in m['objects']:
            if not o['functions']:
                continue
            if o['origin'] != cur:
                cur = o['origin']
                fp.write(f'\n# {cur}\n')
            r = o['ranges'].get('main') or o['ranges'].get('startup') or o['ranges'].get('pre') or ['', '']
            p = o['path'] or f'<{o["origin"]}>'
            extra = f'  [{o["basis"]}]' if o['new'] else ''
            fp.write(f'{p}  {o["cls"]}  {o["stats"]["functions"]}  {o["stats"]["bytes"]}  {r[0]}-{r[1]}{extra}\n')
        rem = [o for o in m['objects'] if not o['functions'] and o['path']]
        if rem:
            fp.write('\n# in the leak VPC list but no retail function (removed, empty, fully inlined, '
                     'or an archive member the linker did not pull)\n')
            for o in rem:
                fp.write(f'{o["path"]}  {o["cls"]}  leak_ext_defs={o["stats"]["leak_ext_defs"]}\n')


def write_twin(mod, m):
    """Stripped-twin address -> file map (scratch): ADDR SIZE FILE NAME."""
    rows = []
    for o in m['objects']:
        for r in o['functions']:
            if r.get('twin'):
                rows.append((int(r['twin'], 16), r['size'], o['path'] or o['origin'], r['name']))
    rows.sort()
    with open(cfg.scratch('twin', os.path.basename(m['twin']) + '.files.txt'), 'w') as fp:
        fp.write(f'# {m["twin"]}: ADDR SIZE(srv) FILE NAME, ported from {os.path.basename(m["srv"])}\n')
        for a, sz, p, n in rows:
            fp.write(f'0x{a:08x} {sz} {p} {n}\n')


def main(argv):
    mods = argv or cfg.ORDER
    for mod in mods:
        m = build(mod)
        write(mod, m)
        write_twin(mod, m)
        t = m['totals']
        print(f'{mod}: {t["functions"]} fns, ev {m["evidence"]}, vpc {m["vpc_order_check"]}', flush=True)
        for c, v in sorted(m['classes'].items()):
            print(f'   {c:28s} {v["files"]:5d} files {v["functions"]:6d} fns {v["bytes"]:9d} B')


if __name__ == '__main__':
    main(sys.argv[1:])
