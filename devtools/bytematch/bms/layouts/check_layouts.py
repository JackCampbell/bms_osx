#!/usr/bin/env python3
"""Check a header tree's class layouts against Black Mesa's retail Linux layouts.

Reads reference.json.gz (written by diff.py: retail vtable slot signatures per
offset_to_top table, and sizeof evidence) and probes the same classes in the
tree with clang for i386-unknown-linux-gnu, exactly as srclayouts.py does
(module VPC defines for LINUX32, scout GCC 4.8 headers). A class passes when
every retail table exists with the same length, every slot named on both
sides has the same signature, and sizeof equals the retail evidence.

Classes the tree doesn't declare (Crowbar-only code) are counted, not failed,
unless --strict. Exit status 1 when anything checked fails.

Usage: check_layouts.py [--tree DIR] [--context NAME ...] [--only CLASS ...]
                        [--no-size] [--strict] [--json OUT] [-v] [-j N]
"""
import argparse
import gzip
import json
import os
import sys
import tempfile

import diff
import paths
import srclayouts


def load_reference(path):
    with gzip.open(path, 'rt') as fh:
        doc = json.load(fh)
    strings = doc['strings']
    out = {}
    for ctx, classes in doc['contexts'].items():
        out[ctx] = {}
        for c, e in classes.items():
            r = {'module': e.get('m'), 'size': e.get('s'), 'size_kind': e.get('k')}
            if 't' in e:
                r['tables'] = [[ott, [strings[i] if i >= 0 else None for i in sl]] for ott, sl in e['t']]
            out[ctx][c] = r
    return out


def check_class(ref, probe, use_size):
    """-> (status, details)."""
    problems = []
    stabs = {t['offset_to_top']: [diff.source_sig(x, None) for x in t['slots']] for t in probe.get('tables', [])}
    for d in diff.compare_tables(ref.get('tables', []), stabs) if ref.get('tables') else []:
        ott = d['offset_to_top']
        if d['status'] == 'missing-table':
            problems.append(f'table at offset {-ott}: missing (retail {d["retail_len"]} slots)')
        elif d['status'] == 'extra-table':
            problems.append(f'table at offset {-ott}: not in retail')
        elif d['status'] != 'match':
            where = '' if ott == 0 else f' (table at offset {-ott})'
            if 'source_offset_to_top' in d:
                where += f', ours at offset {-d["source_offset_to_top"]}'
            msg = [f'slots retail {d["retail_len"]} ours {d["source_len"]}{where}'
                   + (f', first difference at {d["first_diff"]}' if d.get('first_diff') is not None else '')]
            for x in d['added'][:8]:
                msg.append(f'    [{x["index"]}] retail only: {x["retail"] or "(unnamed)"}')
            for x in d['removed'][:8]:
                msg.append(f'    [{x["index"]}] ours only: {x["source"]}')
            for x in d['signature'][:8]:
                msg.append(f'    [{x["index"]}] signature: retail {x["retail"]} ours {x["source"]}')
            if d['moved']:
                msg.append('    reordered: ' + ', '.join(d['moved'][:10]))
            problems.append('\n'.join(msg))
    if use_size and ref.get('size') and probe.get('size') is not None and probe['size'] != ref['size']:
        problems.append(f'sizeof retail {ref["size"]} ({ref["size_kind"]}) ours {probe["size"]}')
    return ('ok' if not problems else 'mismatch'), problems


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tree', default=paths.ROOT)
    ap.add_argument('--reference', default=os.path.join(paths.HERE, 'reference.json.gz'))
    ap.add_argument('--context', nargs='*')
    ap.add_argument('--only', nargs='*')
    ap.add_argument('--no-size', action='store_true')
    ap.add_argument('--strict', action='store_true', help='fail on classes the tree does not declare')
    ap.add_argument('--json')
    ap.add_argument('--verbose', '-v', action='store_true')
    ap.add_argument('-j', type=int, default=max(1, (os.cpu_count() or 4) - 2))
    a = ap.parse_args()
    ref = load_reference(a.reference)
    tree = os.path.abspath(a.tree)
    decls, includers = srclayouts.scan_decls(tree)
    workdir = tempfile.mkdtemp(prefix='bm-layoutcheck-')
    results = {}
    totals = {'ok': 0, 'mismatch': 0, 'probe-failed': 0, 'no-declaration': 0}
    for ctx, classes in ref.items():
        if a.context and ctx not in a.context:
            continue
        want = {c: None for c in classes if not a.only or c in a.only}
        if not want:
            continue
        probes, fails, _ = srclayouts.probe_context(tree, ctx, want, decls, includers, workdir, a.j)
        for c in sorted(want):
            if c in probes:
                st, det = check_class(classes[c], probes[c], not a.no_size)
            else:
                f = fails.get(c, {})
                st = 'probe-failed' if f.get('file') else 'no-declaration'
                det = [f.get('error', '')] if f.get('file') else []
            totals[st] += 1
            results.setdefault(ctx, {})[c] = {'status': st, 'details': det, 'file': (probes.get(c) or fails.get(c, {})).get('file')}
            if st == 'mismatch' or st == 'probe-failed' or (a.verbose and st != 'no-declaration'):
                print(f'{st.upper():14} {ctx}:{c}' + (f'  [{results[ctx][c]["file"]}]' if results[ctx][c]['file'] else ''))
                if a.verbose or st == 'mismatch':
                    for d in det:
                        print('    ' + d.replace('\n', '\n    '))
    print(f"\n{totals['ok']} ok, {totals['mismatch']} mismatch, {totals['probe-failed']} probe failed, "
          f"{totals['no-declaration']} not declared in the tree")
    if a.json:
        json.dump(results, open(a.json, 'w'), indent=1, sort_keys=True)
    bad = totals['mismatch'] + totals['probe-failed'] + (totals['no-declaration'] if a.strict else 0)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
