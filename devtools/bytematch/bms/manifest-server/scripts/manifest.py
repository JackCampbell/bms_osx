#!/usr/bin/env python3
"""Build the server manifest from the assignment (assign.py), the code comparison (compare.py), the
srv -> stripped port (port.py) and the reference objects.

Writes into devtools/bytematch/bms/manifest-server/:
  server.manifest.json   per TU in link order: path, identity evidence, classification, class list and
                         every function (srv + server.so address, size, kind, evidence, SDK match level)
  server_sources.vpc     VPC-style $File list in link order (loose objects, then archive members)
  server_link_order.txt  makefile-style object list in link order with one-line evidence per TU
  SUMMARY.md             totals per class and the per-directory table"""
import collections, json, os, pickle, re, sys
import cfg
import srcindex as S

CLASSES = ('sdk-unchanged', 'sdk-modified', 'sdk-relocated', 'crowbar-new', 'runtime')
LIB_OF = {'tier1': 'tier1', 'tier2': 'tier2', 'tier3': 'tier3', 'mathlib': 'mathlib', 'particles': 'particles',
          'dmxloader': 'dmxloader', 'bitmap': 'bitmap', 'vtf': 'vtf', 'raytrace': 'raytrace'}
SKIP_REF = re.compile(r'^(_GLOBAL__sub_I_|__x86\.get_pc_thunk|__i686\.get_pc_thunk|__tcf_\d)')


def vpc_key(p, sdk_vpc):
    if p in sdk_vpc:
        return sdk_vpc[p].upper()
    return (p[len('game/server/'):] if p.startswith('game/server/') else '../../' + p).upper()


def lib_of(p, base):
    if base.startswith('choreo'):
        return 'choreoobjects'
    if p and p.startswith('public/materialsystem/MaterialSystemUtil'):
        return 'tier2'
    return LIB_OF.get((p or '').split('/')[0], 'unknown')


def vpc_keys(p, sdk_vpc):
    """game/server files appear in VPC both relative to game/server and as $SRCDIR/game/server/..."""
    ks = {vpc_key(p, sdk_vpc)}
    if p.startswith('game/server/'):
        ks.add(('../../' + p).upper())
    return ks


def infer_paths(slots, sdk_vpc):
    """Directory for TUs without a known path, from the VPC sort order around them.

    Stretches of loose TUs between SDK files placed by VPC order are split into ascending runs of
    uppercased basenames (a break means another directory). A run that contains a path seen in a
    __FILE__ string lends its directory to the run; otherwise a directory fits if the file sorts
    between the stretch's known neighbours."""
    loose = [k for k, s in enumerate(slots) if not s.get('archive')]
    anchor = {k for k in loose if slots[k]['ident'] == 'vpc-order'}
    out, grp, stretch = {}, {}, {}
    g, st, last = 0, 0, None
    for k in loose:
        if k in anchor:
            last = None
            continue
        b = slots[k]['base'].upper()
        if last is None:
            st += 1
        if last is None or b < last:
            g += 1
        grp[k], stretch[k] = g, st
        last = b
    runs_in = collections.defaultdict(set)
    size_of = collections.Counter(stretch.values())
    for k, s_ in stretch.items():
        runs_in[s_].add(grp[k])
    group_dir = {}
    for k, gg in grp.items():
        if slots[k]['ident'] == '__FILE__' and slots[k].get('path'):
            group_dir[gg] = (os.path.dirname(slots[k]['path']), slots[k]['path'])
    for k in loose:
        s = slots[k]
        if s.get('path'):
            continue
        prev = max((j for j in anchor if j < k), default=None)
        nxt = min((j for j in anchor if j > k), default=None)
        pp = slots[prev]['path'] if prev is not None else None
        np_ = slots[nxt]['path'] if nxt is not None else None
        pk = vpc_key(pp, sdk_vpc) if pp else ''
        nk = vpc_key(np_, sdk_vpc) if np_ else '\x7f'
        b = s['base']
        between = f'between {pp or "start"} and {np_ or "end"}'
        if grp.get(k) in group_dir:
            d, src = group_dir[grp[k]]
            out[k] = (f'{d}/{b}', f'same ascending sort run as {src} (seen in a __FILE__ string)')
            continue
        # a short single-run insertion lives next to its neighbours; longer or broken stretches are
        # Crowbar subdirectories
        if len(runs_in[stretch[k]]) == 1 and size_of[stretch[k]] <= 3:
            hit = None
            for d in dict.fromkeys(os.path.dirname(x) for x in (pp, np_) if x):
                p = f'{d}/{b}'
                if any(pk <= x <= nk for x in vpc_keys(p, sdk_vpc)):
                    hit = (p, f'sorts {between}, next to its neighbours in {d}/')
                    break
            if hit:
                out[k] = hit
                continue
        guess = None
        for side in ('game/server', 'game/shared'):
            # some file under the directory prefix x can sort between pk and nk
            if any(x <= nk and x + '\uffff' >= pk for x in vpc_keys(f'{side}/bms/', sdk_vpc)):
                guess = (f'{side}/bms/{b}', f'{side}/bms/ sorts {between}; subdirectory not determined '
                                            f'(sort run {grp[k]})')
                break
        out[k] = guess or (None, f'no directory sorts {between}')
    return out, grp


def main(argv):
    R = json.load(open(cfg.scratch('retail_srv.json')))
    A = json.load(open(cfg.scratch('assign_srv.json')))
    CMP = {int(k): v for k, v in json.load(open(cfg.scratch('compare_srv.json'))).items()}
    PORT = {int(k): v for k, v in json.load(open(cfg.scratch('port_srv.json'))).items()} \
        if os.path.exists(cfg.scratch('port_srv.json')) else {}
    objs = pickle.load(open(f'{cfg.WORK}/refobjs.pkl', 'rb'))
    I = S.Index()
    sdk_cpp = [l.strip() for l in open(f'{cfg.WORK}/ref/sdk_cppfiles.txt') if l.strip()]
    sdk_vpc = {os.path.normpath(os.path.join('game/server', p)): p for p in sdk_cpp}
    slots = A['slots']
    first_lib = A['first_lib']

    ref_by_src = {}
    for ok, o in sorted(objs.items(), key=lambda kv: kv[0].startswith('leak:')):   # sdk objects first
        if o['src'] and o['src'] not in ref_by_src:
            ref_by_src[o['src']] = o

    # every retail function -> slot
    fn_slot = {f['a']: f['slot'] for f in A['funcs']}
    afun = {f['a']: f for f in A['funcs']}
    startup_slot = {s['startup']: k for k, s in enumerate(slots) if s.get('startup')}
    name_slot = {}
    for f in A['funcs']:
        if f['name']:
            name_slot.setdefault(S.norm(f['name']), f['slot'])
    runtime = []
    extra_rows = []
    for f in R['funcs']:
        if f['region'] == 'startup':
            fn_slot[f['a']] = startup_slot[f['a']]
            extra_rows.append((f, 'startup'))
        elif f['region'] == 'unlikely':
            k = name_slot.get(S.norm(f['names'][0]))
            if k is not None:
                fn_slot[f['a']] = k
                extra_rows.append((f, 'unlikely'))
            else:
                runtime.append(f)
        elif f['region'] == 'crt':
            runtime.append(f)
    tool = {f['a'] for f in A['funcs'] if f['kind'] == 'toolchain'}

    infer, grp = infer_paths(slots, sdk_vpc)
    prev_lib = None
    for k, s in enumerate(slots):
        if not s.get('archive'):
            continue
        if s.get('path'):
            prev_lib = os.path.dirname(s['path'])
        elif prev_lib:
            infer[k] = (f'{prev_lib}/{s["base"]}', f'archive member between {prev_lib}/ members; '
                                                   f'not in the SDK or the leak (newer {prev_lib})')
    per = collections.defaultdict(list)
    rf = {f['a']: f for f in R['funcs']}
    for a, k in fn_slot.items():
        if a not in tool:
            per[k].append(a)

    tus = []
    for k, s in enumerate(slots):
        addrs = sorted(per.get(k, []))
        path = s.get('path')
        ident = s['ident']
        dir_basis = None
        if not path and k in infer:
            path, dir_basis = infer[k]
        archive = bool(s.get('archive'))
        sdk_path = s.get('path') if ident in ('vpc-order', 'archive', 'no-static-init') else None
        if ident == 'basename-only':
            sdk_path = (s.get('same_name') or [None])[0]
        ref = ref_by_src.get(sdk_path) if sdk_path else None
        ref_own = {}
        if ref:
            for rfn in ref['funcs']:
                if rfn['sec'] != 'comdat' and not SKIP_REF.match(rfn['name']):
                    ref_own[S.norm(rfn['name'])] = rfn['size']
        functions, classes = [], collections.Counter()
        present, lv, ref_bytes, ret_bytes, extra_own = set(), collections.Counter(), 0, 0, 0
        for a in addrs:
            f = rf[a]
            af = afun.get(a)
            nm = f['names'][0] if f['names'] else None
            kind = af['kind'] if af else ('startup' if f['region'] == 'startup' else 'part')
            n = S.norm(nm) if nm else None
            cmpv = CMP.get(a)
            row = dict(srv=a, so=PORT.get(a, [None])[0], size=f['size'], name=nm, dem=f['dem'][0] if f['dem'] else None,
                       kind=kind, how=af['how'] if af else f['region'], phase=(af or {}).get('phase', f['region']),
                       sdk_def=(af or {}).get('cands', [])[:2],
                       header=(af or {}).get('hdr', [])[:1], ref=cmpv[0] if cmpv else None)
            if len(f['names']) > 1:
                row['aliases'] = f['names'][1:]
            functions.append(row)
            if af and kind != 'comdat' and row['dem']:
                core = row['dem'].split('(')[0]
                if '::' in core and not core.startswith(('non-virtual thunk', 'virtual thunk')):
                    classes[core.rsplit('::', 1)[0]] += 1
            if n and n in ref_own:
                if n not in present and cmpv:
                    lv[cmpv[0]] += 1
                    ref_bytes += cmpv[2]
                    ret_bytes += cmpv[3]
                present.add(n)
            elif af and kind in ('unknown', 'moved', 'local-hdr') and not (sdk_path and sdk_path in af['cands']):
                extra_own += 1
        own = sum(1 for r in functions if r['kind'] in ('anchor', 'unknown', 'moved', 'local-hdr'))
        # classification
        cls, why, grade = None, '', None
        if ref_own:
            pres = len(present) / len(ref_own)
            npres = max(1, len(present))
            same = (lv['exact'] + lv['canon']) / npres
            shape = (lv['exact'] + lv['canon'] + lv['shape']) / npres
            ratio = ret_bytes / ref_bytes if ref_bytes else 0
            stats = dict(sdk_functions=len(ref_own), present=len(present), presence=round(pres, 3),
                         exact=lv['exact'], canon=lv['canon'], shape=lv['shape'], differ=lv['differ'],
                         extra_functions=extra_own, size_ratio=round(ratio, 3))
            grade = 'identical' if same >= 0.9 else 'same-shape' if shape >= 0.9 else \
                'mostly-identical' if same >= 0.5 else 'bodies-differ'
            if ident == 'basename-only':
                cls = 'sdk-relocated' if pres >= 0.3 else 'crowbar-new'
                why = f'Crowbar file named like {sdk_path}; {len(present)}/{len(ref_own)} of its functions here'
            elif pres >= 0.95 and extra_own <= max(1, 0.05 * own) and 0.9 <= ratio <= 1.1:
                cls = 'sdk-unchanged'
                why = f'all {len(ref_own)} SDK functions present, {extra_own} added, size ratio {ratio:.2f}; ' \
                      f'code {grade} ({lv["exact"] + lv["canon"]} identical, {lv["shape"]} same shape)'
            else:
                cls = 'sdk-modified'
                why = f'{len(present)}/{len(ref_own)} SDK functions, {extra_own} added, size ratio {ratio:.2f}, ' \
                      f'{lv["exact"] + lv["canon"]} identical, {lv["shape"]} same shape'
        elif sdk_path and ident != 'basename-only':
            stats = {}
            anch = sum(1 for r in functions if sdk_path in r['sdk_def'])
            cls = 'sdk-modified' if extra_own else 'sdk-unchanged'
            why = f'no reference object; {anch} functions defined in {sdk_path}, {extra_own} unknown'
        else:
            stats = {}
            cls = 'crowbar-new'
            why = 'no SDK/leak file of this name' if ident == 'new' else \
                f'no reference object for same-name {sdk_path}' if sdk_path else ident
        ev = collections.Counter(r['how'] for r in functions)
        tus.append(dict(link_index=k, file=path, basename=s['base'], identity=ident, dir_basis=dir_basis,
                        sort_group=grp.get(k), object=('archive:lib' + lib_of(path, s['base']) + '.a') if archive else 'loose',
                        static_init=s.get('startup') is not None, sdk_file=sdk_path,
                        classification=cls, code_match=grade, why=why, stats=stats,
                        n_functions=len(functions), bytes=sum(r['size'] for r in functions),
                        n_comdat=sum(1 for r in functions if r['kind'] == 'comdat'),
                        n_comdat_tail=sum(1 for r in functions if r['phase'] == 'tail'),
                        n_text=sum(1 for r in functions if r['phase'] != 'tail'),
                        evidence=dict(ev), classes=[c for c, _ in classes.most_common()],
                        srv_range=[addrs[0], addrs[-1] + rf[addrs[-1]]['size']] if addrs else None,
                        data_bss=A['data_ranges'].get(str(k)),
                        functions=functions))
    # runtime objects (crt, libgcc, libgcc_eh, libc_nonshared)
    rt = [rf[a] for a in sorted(tool)] + runtime
    tus.append(dict(link_index=len(slots), file='<toolchain runtime: crt*.o, libgcc.a, libgcc_eh.a, libc_nonshared.a>',
                    basename=None, identity='toolchain', object='runtime', classification='runtime', why='',
                    stats={}, n_functions=len(rt), bytes=sum(f['size'] for f in rt), n_comdat=0, evidence={},
                    classes=[], functions=[dict(srv=f['a'], so=PORT.get(f['a'], [None])[0], size=f['size'],
                                                name=f['names'][0] if f['names'] else None,
                                                dem=f['dem'][0] if f['dem'] else None, kind='runtime')
                                           for f in sorted(rt, key=lambda f: f['a'])]))

    # SDK hl2mp server files with no TU
    have = {t['sdk_file'] for t in tus if t.get('sdk_file')} | {t['file'] for t in tus if t.get('file')}
    moved_to = collections.defaultdict(collections.Counter)
    for t in tus:
        for r in t['functions']:
            for p in r.get('sdk_def') or ():
                if p != t.get('file'):
                    moved_to[p][t['file'] or t['basename']] += 1
    removed = []
    for p in sorted(sdk_vpc):
        if p in have:
            continue
        ref = ref_by_src.get(p)
        nref = sum(1 for f in ref['funcs'] if f['sec'] != 'comdat' and not SKIP_REF.match(f['name'])) if ref else None
        removed.append(dict(file=p, sdk_functions=nref, found_elsewhere=dict(moved_to[p].most_common(5)),
                            classification='sdk-removed' if not moved_to[p] else 'sdk-removed-merged'))

    nso = sum(1 for t in tus for r in t['functions'] if r.get('so') is not None)
    man = dict(schema=1, module='bms/bin/server_srv.so', stripped='bms/bin/server.so', build='26713286',
               build_root='/workspace/src', sdk=f'Source SDK 2013 MP {cfg.SDK_REV}',
               notes=['functions in address (= emission) order inside each TU; each function is an array in '
                      'function_fields order',
                      'srv/so: function start in server_srv.so / server.so (null: no twin found)',
                      'kind: anchor (defined in a .cpp of the SDK/leak index), comdat (header inline / template '
                      'instance; placed in the first TU that emitted it), unknown (no SDK definition), moved (SDK '
                      'function whose SDK file has no TU of its own), local-hdr (static function from a header)',
                      'phase: text (the TU\'s own .text) or tail (after the TU\'s first COMDAT: inline/template '
                      'code; unknown functions here are most likely inline in a header)',
                      'how: evidence that placed the function in this TU (anchor, anchor-same-name, '
                      'static-init, data, class, adjacency = only its neighbours)',
                      'ref: same-name comparison against the scout g++-4.8 SDK/leak reference objects'],
               totals={}, tus=tus, sdk_removed=removed)
    tot = collections.defaultdict(lambda: dict(files=0, functions=0, bytes=0))
    for t in tus:
        c = tot[t['classification']]
        c['files'] += 1
        c['functions'] += t['n_functions']
        c['bytes'] += t['bytes']
    tot['sdk-removed'] = dict(files=len(removed), functions=0, bytes=0)
    man['totals'] = dict(tot)
    man['coverage'] = dict(functions=sum(t['n_functions'] for t in tus), srv_functions=len(R['funcs']),
                           ported_to_server_so=nso)
    os.makedirs(cfg.LANE, exist_ok=True)
    fields = ['srv', 'so', 'size', 'kind', 'phase', 'how', 'name', 'dem', 'sdk_def', 'header', 'ref', 'aliases']
    man['function_fields'] = fields

    def packed(t):
        t = dict(t)
        t['functions'] = [[r.get(x) for x in fields] for r in t['functions']]
        return json.dumps(t, separators=(',', ':'))

    with open(os.path.join(cfg.LANE, 'server.manifest.json'), 'w') as fp:   # one TU per line
        head = {k: v for k, v in man.items() if k not in ('tus', 'sdk_removed')}
        fp.write(json.dumps(head, indent=1)[:-2] + ',\n"tus": [\n')
        fp.write(',\n'.join(packed(t) for t in man['tus']))
        fp.write('\n],\n"sdk_removed": [\n')
        fp.write(',\n'.join(json.dumps(t, separators=(',', ':')) for t in man['sdk_removed']))
        fp.write('\n]\n}\n')

    # VPC / makefile lists
    vpc = ['// Black Mesa server (bms/bin/server_srv.so, build 26713286): sources in link order, reconstructed',
           '// by devtools/bytematch/bms/manifest-server/scripts/manifest.py. "?" = directory inferred, not seen.', '',
           '$Project "Server (BMS) - reconstructed link order"', '{', '\t$Folder "Source Files"', '\t{']
    mk = ['# object link order of server_srv.so (loose objects, then archive members as pulled)', '']
    cur_lib = None
    for t in tus:
        if t['identity'] == 'toolchain':
            continue
        p = t['file'] or f'?/{t["basename"]}'
        tag = '' if t['identity'] in ('vpc-order', 'archive', 'no-static-init', '__FILE__') else '  // ? ' + (t['dir_basis'] or t['identity'])
        if t['object'] == 'loose':
            vpc.append(f'\t\t$File "$SRCDIR\\{p.replace("/", chr(92))}"{tag}')
        else:
            if t['object'] != cur_lib:
                if cur_lib is None:
                    vpc += ['\t}', '\t$Folder "Link Libraries (archive members in pull order)"', '\t{']
                cur_lib = t['object']
                vpc.append(f'\t\t// {t["object"][8:]}')
            vpc.append(f'\t\t//   {p}')
        mk.append(f'{t["link_index"]:4d}  {t["object"]:24s} {p:70s} {t["classification"]:22s} '
                  f'{t["n_functions"]:5d} fn {t["bytes"]:8d} B')
    vpc += ['\t}', '}']
    open(os.path.join(cfg.LANE, 'server_sources.vpc'), 'w').write('\n'.join(vpc) + '\n')
    open(os.path.join(cfg.LANE, 'server_link_order.txt'), 'w').write('\n'.join(mk) + '\n')

    # summary
    lines = ['# server_srv.so manifest summary', '',
             f'Build 26713286. {man["coverage"]["functions"]} of {len(R["funcs"])} functions placed in '
             f'{sum(1 for t in tus if t["identity"] != "toolchain")} translation units; '
             f'{nso} paired with stripped server.so.', '',
             '| class | files | functions | bytes |', '|---|---:|---:|---:|']
    for c in CLASSES + ('sdk-removed',):
        if c in man['totals']:
            v = man['totals'][c]
            lines.append(f'| {c} | {v["files"]} | {v["functions"]} | {v["bytes"]} |')
    grades = collections.Counter((t['classification'], t.get('code_match')) for t in tus
                                 if t['classification'] in ('sdk-unchanged', 'sdk-modified'))
    lines += ['', 'Code match of SDK files against the scout g++-4.8 reference objects (same-name functions):', '',
              '| class | identical | same-shape | mostly-identical | bodies-differ | no reference |',
              '|---|---:|---:|---:|---:|---:|']
    for c in ('sdk-unchanged', 'sdk-modified'):
        lines.append(f'| {c} | ' + ' | '.join(str(grades[(c, g)]) for g in
                                              ('identical', 'same-shape', 'mostly-identical', 'bodies-differ', None)) + ' |')
    lines += ['', '## Per directory', '',
              '| directory | files | unchanged | modified | relocated | crowbar-new | functions | bytes |',
              '|---|---:|---:|---:|---:|---:|---:|---:|']
    d = collections.defaultdict(lambda: collections.Counter())
    for t in tus:
        if t['identity'] == 'toolchain':
            continue
        dn = os.path.dirname(t['file']) if t['file'] else '?'
        if t['object'] != 'loose':
            dn = f'{dn} ({t["object"][8:]})'
        d[dn]['files'] += 1
        d[dn][t['classification']] += 1
        d[dn]['functions'] += t['n_functions']
        d[dn]['bytes'] += t['bytes']
    for dn in sorted(d, key=lambda x: -d[x]['bytes']):
        c = d[dn]
        lines.append(f'| {dn} | {c["files"]} | {c["sdk-unchanged"]} | {c["sdk-modified"]} | '
                     f'{c["sdk-relocated"]} | {c["crowbar-new"]} | {c["functions"]} | {c["bytes"]} |')
    open(os.path.join(cfg.LANE, 'SUMMARY.md'), 'w').write('\n'.join(lines) + '\n')
    print(json.dumps(man['totals'], indent=1), man['coverage'])


if __name__ == '__main__':
    main(sys.argv[1:])
