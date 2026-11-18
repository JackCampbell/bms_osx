#!/usr/bin/env python3
"""engine.so (client engine): client-only leak files and the still-unnamed code regions.

engine_srv.so is a separate `/dedicated` build, so engine.so has a large client-only part. Names for
engine.so come from the symbol survey (symbols/out/<build>/engine.lnx.csv: `_srv` twin ports, `_srv`
pool, HL2 macOS reference heuristics, exports). The same TU assignment as for the `_srv` modules runs
against the leak's client (non-dedicated) VPC file list; unnamed functions are then placed by position
between named neighbours, which in VPC link order bounds the client-only files.

Writes engine.client.json and link/engine.so.txt; per-function detail goes to the scratch directory
(manifests/engine.client.full.json, twin/engine.so.files.txt).

usage: engine_client.py
"""
import collections, csv, json, os
import cfg, elfmod, leakdb
from assign import RF, assign
from manifest import classify, fn_row

SRV_METHODS = ('srv-twin', 'srv-twin-order', 'srv-pool')


def load_names():
    p = f'{cfg.SYMBOLS_OUT}/engine.lnx.csv'
    rows = {}
    for r in csv.DictReader(open(p)):
        rows[int(r['address'], 16)] = r
    return rows, dict(path=p, mtime=os.path.getmtime(p), rows=len(rows))


def name_group(m):
    if not m:
        return 'unnamed'
    if m in SRV_METHODS:
        return 'engine_srv/_srv pool'
    if m == 'symbol':
        return 'export'
    if m.startswith('hl2ref'):
        return 'HL2 macOS reference'
    return 'other heuristics'


def main():
    pj = leakdb.load_projects()
    norm = pj['modules']['engine']['norm']['files']
    srvf = pj['modules']['engine']['srv']['files']
    client_only = [f for f in norm if f not in set(srvf)]
    srv_only = [f for f in srvf if f not in set(norm)]
    db = leakdb.DB('engine', 'norm')
    img = elfmod.Module(cfg.twin_path('engine'))
    names, ninfo = load_names()
    funcs = []
    for a in img.starts:
        f = img.funcs[a]
        r = names.get(a)
        nm = r['name'] if r and r['name'] else None
        dem = r['demangled'] if r and r['name'] else None
        if nm is None and f.name:
            nm, dem = f.name, f.dem
        rf = RF(a, f.size, nm, dem)
        if r:
            rf.nmethod = r['method'] or None
            rf.nconf = float(r['confidence']) if r['confidence'] else None
            if r['third_party'] == '1':
                rf.kind = 'third-party'
        funcs.append(rf)
    refs = img.string_refs(img.source_strings())
    tus = assign(funcs, db, refs)
    by_tu = collections.defaultdict(list)
    for f in funcs:
        by_tu[f.tu].append(f)
    # per-file view
    objs = []
    def okey(t):
        fs = by_tu[t.idx]
        m = [f.addr for f in fs if f.block == 'main']
        return (0, min(m)) if m else (1, min(f.addr for f in fs))
    for t in sorted((t for t in tus if by_tu.get(t.idx)), key=okey) + [t for t in tus if not by_tu.get(t.idx)]:
        fs = by_tu.get(t.idx, [])
        c, st = classify(t, fs, db, False)
        named = [f for f in fs if f.name]
        st['named'] = len(named)
        st['named_bytes'] = sum(f.size for f in named)
        st['by_name_source'] = dict(collections.Counter(name_group(f.nmethod or ('symbol' if f.name else None))
                                                        for f in fs))
        main = [f for f in fs if f.block == 'main']
        rng = [hex(min(f.addr for f in main)), hex(max(f.addr + f.size for f in main))] if main else None
        st.pop('missing_external_names', None)
        objs.append(dict(path=t.path, origin=t.origin, cls=c, new=t.new, basis=t.basis, third_party=t.third,
                         client_only=t.path in client_only, range=rng, stats=st))
    # unnamed first-party regions
    srv_libs = set(pj['modules']['engine']['srv']['libs'])
    tu_origin = {t.path: t.origin for t in tus if t.path}

    def category(path):
        if path is None:
            return 'unplaced'
        o = tu_origin.get(path, 'module')
        if o == 'module':
            return 'client-only file' if path in client_only else 'shared file (client-side code)'
        if o.startswith('lib:'):
            return 'shared library' if o[4:] in srv_libs else 'client-only library'
        return o
    regions, cur = [], []
    pos = {f.addr: k for k, f in enumerate(funcs)}

    def flush():
        if cur:
            tuc = collections.Counter(tus[f.tu].path if f.tu is not None else None for f in cur)
            prev = next((funcs[k] for k in range(pos[cur[0].addr] - 1, -1, -1) if funcs[k].name), None)
            regions.append(dict(start=hex(cur[0].addr), end=hex(cur[-1].addr + cur[-1].size), functions=len(cur),
                                bytes=sum(f.size for f in cur), block=cur[0].block,
                                files={k or '?': v for k, v in tuc.most_common()},
                                client_only=any(k in client_only for k in tuc if k),
                                after=prev.dem if prev else None))
    for f in funcs:
        if not f.name and f.kind != 'third-party':
            if cur and (cur[-1].tu != f.tu):
                flush()
                cur = []
            cur.append(f)
        else:
            flush()
            cur = []
    flush()
    bycat = collections.defaultdict(lambda: [0, 0])
    for f in funcs:
        if not f.name and f.kind != 'third-party':
            c = category(tus[f.tu].path if f.tu is not None else None)
            bycat[c][0] += 1
            bycat[c][1] += f.size
    tot = collections.Counter()
    totb = collections.Counter()
    for f in funcs:
        g = 'third-party' if f.kind == 'third-party' else ('toolchain' if f.kind == 'toolchain' else
                                                           name_group(f.nmethod or ('symbol' if f.name else None)))
        tot[g] += 1
        totb[g] += f.size
    co = [o for o in objs if o['client_only']]
    co_placed = [o for o in co if o['stats']['functions']]
    out = dict(
        binary=cfg.twin_path('engine'), names=ninfo,
        totals=dict(functions=len(funcs), bytes=sum(f.size for f in funcs),
                    by_name_source={k: dict(functions=tot[k], bytes=totb[k]) for k in tot}),
        client_only_files=dict(listed=len(client_only), placed=len(co_placed),
                               functions=sum(o['stats']['functions'] for o in co),
                               bytes=sum(o['stats']['bytes'] for o in co),
                               named=sum(o['stats']['named'] for o in co),
                               named_bytes=sum(o['stats']['named_bytes'] for o in co)),
        srv_only_files=srv_only, client_only=client_only,
        unnamed_regions=dict(count=len(regions), functions=sum(r['functions'] for r in regions),
                             bytes=sum(r['bytes'] for r in regions),
                             by_category={k: dict(functions=v[0], bytes=v[1]) for k, v in bycat.items()}),
        objects=objs, regions=regions)
    json.dump(out, open(os.path.join(cfg.OUT, 'engine.client.json'), 'w'), separators=(',', ':'))
    full = dict(out, functions=[dict(fn_row(f), file=tus[f.tu].path if f.tu is not None else None,
                                     name_method=f.nmethod) for f in funcs])
    json.dump(full, open(cfg.scratch('manifests', 'engine.client.full.json'), 'w'), separators=(',', ':'))
    with open(cfg.scratch('twin', 'engine.so.files.txt'), 'w') as fp:
        fp.write('# engine.so: ADDR SIZE FILE NAME (name empty = unnamed; file by assign.py evidence)\n')
        for f in funcs:
            p = tus[f.tu].path or tus[f.tu].origin if f.tu is not None else (f.kind or '?')
            fp.write(f'0x{f.addr:08x} {f.size} {p} {f.name or ""}\n')
    with open(os.path.join(cfg.OUT, 'engine.so.unnamed.txt'), 'w') as fp:
        fp.write('# engine.so unnamed first-party code (not named by the symbol survey), merged per placed file\n')
        fp.write('# columns: start end bytes functions block category file  [previous named function]\n')
        for r in regions:
            fl = ','.join(r['files'])
            cat = category(next(iter(r['files'])) if '?' not in r['files'] else None)
            fp.write(f'{r["start"]} {r["end"]} {r["bytes"]} {r["functions"]} {r["block"]} {cat.replace(" ", "_")} '
                     f'{fl}  [{r["after"] or ""}]\n')
    with open(os.path.join(cfg.OUT, 'link', 'engine.so.txt'), 'w') as fp:
        fp.write('# engine.so (client engine) objects in retail order; names from the symbol survey\n')
        fp.write('# columns: path  class  client-only  functions  named  bytes  named-bytes  range\n')
        for o in objs:
            s = o['stats']
            if not s['functions']:
                continue
            r = o['range'] or ['', '']
            fp.write(f'{o["path"] or "<" + o["origin"] + ">"}  {o["cls"]}  {"C" if o["client_only"] else "-"}  '
                     f'{s["functions"]}  {s["named"]}  {s["bytes"]}  {s["named_bytes"]}  {r[0]}-{r[1]}\n')
        fp.write('\n# client-only leak files with no placed function\n')
        for o in co:
            if not o['stats']['functions']:
                fp.write(f'{o["path"]}\n')
    print(json.dumps({k: out[k] for k in ('totals', 'client_only_files', 'unnamed_regions')}, indent=1))


if __name__ == '__main__':
    main()
