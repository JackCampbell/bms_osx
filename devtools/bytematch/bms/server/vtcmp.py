#!/usr/bin/env python3
"""Side-by-side retail vs source layout of server classes: vtable slots and members.

Retail slots come from the layouts lane's reference.json.gz, retail member offsets from
the datatables lane's server_srv.json (datadesc fields and SendTable props), our side
from the layouts lane's clang probe (srclayouts.probe_context) run on --tree.

usage: vtcmp.py [--tree DIR] [--context server] [--slots|--fields] CLASS [...]
Env: BMS_LAYOUTS (layouts lane dir, default ../layouts next to this script, else the
bms-layouts worktree), BMS_DATATABLES (server_srv.json from the datatables lane).
"""
import argparse
import difflib
import json
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
LAYOUTS = os.environ.get('BMS_LAYOUTS') or next(
    (p for p in (os.path.join(HERE, '..', 'layouts'),
                 '/Users/yashsingh/.t3/worktrees/source-engine/t3-01c7e730-8cbb882f9edfffb1/devtools/bytematch/bms/layouts')
     if os.path.exists(os.path.join(p, 'check_layouts.py'))), None)
DATATABLES = os.environ.get('BMS_DATATABLES', '/Volumes/Storage/sco/bms-survey/datatables-scratch/server_srv.json')
sys.path.insert(0, LAYOUTS)
import check_layouts  # noqa: E402
import diff  # noqa: E402
import srclayouts  # noqa: E402


def retail_members(cls):
    d = json.load(open(DATATABLES))
    out = {}
    for m in d['datamaps']:
        if m['cls'] == cls:
            for f in m['fields']:
                if f['offset'] or f['type'] != 'FIELD_VOID':
                    out.setdefault(f['name'], f['offset'])
    want = 'DT_' + cls[1:] if cls.startswith('C') else None
    for t in d['sendtables']:
        if t['name'] == want:
            for p in t['props']:
                if p['type'] != 'DPT_DataTable' or p['offset']:
                    out.setdefault(p['name'], p['offset'])
    sizes = sorted({f['size'] for f in d['factories'] if f['cls'] == cls})
    return out, sizes


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', default=ROOT)
    ap.add_argument('--context', default='server')
    ap.add_argument('--slots', action='store_true')
    ap.add_argument('--fields', action='store_true')
    ap.add_argument('--all', action='store_true', help='print matching slots too')
    ap.add_argument('classes', nargs='+')
    a = ap.parse_args()
    both = not a.slots and not a.fields
    ref = check_layouts.load_reference(os.path.join(LAYOUTS, 'reference.json.gz'))[a.context]
    tree = os.path.abspath(a.tree)
    if os.path.exists(os.path.join(tree, 'game', 'server', 'server_bms.vpc')):
        srclayouts.CONTEXTS['server'].update(vpc='game/server/server_bms.vpc', drop=[])
    decls, includers = srclayouts.scan_decls(tree)
    want = {c: None for c in a.classes}
    probes, fails, _ = srclayouts.probe_context(tree, a.context, want, decls, includers,
                                                tempfile.mkdtemp(prefix='bm-vtcmp-'), 4)
    for c in a.classes:
        p = probes.get(c)
        if p is None:
            print(f'== {c}: probe failed {fails.get(c)}')
            continue
        r = ref.get(c, {})
        print(f'== {c} [{p.get("file")}] sizeof retail {r.get("size")} ({r.get("size_kind")}) ours {p.get("size")}')
        if a.slots or both:
            stabs = {t['offset_to_top']: [diff.source_sig(x, None) for x in t['slots']] for t in p.get('tables', [])}
            for ott, rs in r.get('tables', []):
                ss = stabs.get(ott, [])
                rn = [diff.norm_sig(x) if x else '?' for x in rs]
                sn = [diff.norm_sig(x) for x in ss]
                print(f'-- table offset_to_top {ott}: retail {len(rs)} ours {len(ss)}')
                sm = difflib.SequenceMatcher(None, rn, sn, autojunk=False)
                for op, i1, i2, j1, j2 in sm.get_opcodes():
                    if op == 'equal':
                        if a.all:
                            for k in range(i2 - i1):
                                print(f'   {i1 + k:4} {j1 + k:4}  {rs[i1 + k]}')
                        continue
                    for k in range(max(i2 - i1, j2 - j1)):
                        ri = i1 + k if i1 + k < i2 else None
                        sj = j1 + k if j1 + k < j2 else None
                        print(f' {op[0]} {ri if ri is not None else "":>4} {sj if sj is not None else "":>4}  '
                              f'{rs[ri] if ri is not None else "":60} | {ss[sj] if sj is not None else ""}')
        if a.fields or both:
            rm, sizes = retail_members(c)
            ours = {f[2]: f[0] for f in p.get('fields', [])}
            rows = sorted(set(rm) | set(ours), key=lambda n: (rm.get(n, ours.get(n, 0)), n))
            print(f'-- members (retail factory sizes {sizes})')
            for n in rows:
                ro, so = rm.get(n), ours.get(n)
                mark = ' ' if ro == so else ('R' if so is None else ('S' if ro is None else '*'))
                d = f'{so - ro:+d}' if ro is not None and so is not None and ro != so else ''
                print(f' {mark} {n:40} retail {ro if ro is not None else "-":>6}  ours {so if so is not None else "-":>6} {d}')


if __name__ == '__main__':
    main()
