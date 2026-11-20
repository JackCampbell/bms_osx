#!/usr/bin/env python3
"""Strict function matcher for bms-gameui-basemod: wraps linux/fnmatch_named.py's strict_exact()
and keeps found_at addresses so ui/coverage.py, ui/summarize.py and gbm_range.py work unchanged.

usage: gbm_fnmatch.py [--json out.json] [--quiet] [--retail-map MAP [--min-conf C]] [--no-strict]
                      <retail.so> <obj.o|dir> [...]
"""
import argparse
import collections
import importlib.util
import json
import os
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))


def _load_matcher():
    path = os.path.join(_HERE, '..', 'linux', 'fnmatch_named.py')
    spec = importlib.util.spec_from_file_location('fnmatch_strict', path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    if not hasattr(m, 'strict_exact'):
        sys.exit('gbm_fnmatch.py: linux/fnmatch_named.py lacks strict_exact()')
    return m


M = _load_matcher()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json')
    ap.add_argument('--quiet', action='store_true')
    ap.add_argument('--no-search', action='store_true', help='skip name-independent search')
    ap.add_argument('--retail-map', help='name map for a stripped retail module (ADDR NAME SIZE [CONF ...])')
    ap.add_argument('--min-conf', type=float, default=0.0, help='skip map rows below this confidence')
    ap.add_argument('--high', type=float, default=0.9, help='map confidence a call target needs')
    ap.add_argument('--no-strict', dest='strict', action='store_false',
                    help='diagnostics only: masked bytes alone decide exact')
    ap.add_argument('retail')
    ap.add_argument('objs', nargs='+')
    a = ap.parse_args()
    R = M.load_retail(a.retail, [a.retail_map] if a.retail_map else [], a.min_conf, targets=a.strict)
    fns = [(o, fn) for o in M.iter_objs(a.objs) for fn in M.obj_functions(o, refs=a.strict)]
    if a.strict:
        R['T']['min_conf'] = a.high
        for o, fn in fns:
            if fn['bind'] != 'STB_LOCAL':
                R['T']['ours'].setdefault(fn['name'], (fn['code'], fn['mask']))

    def exact_at(fn, addr, size):
        rb = M.retail_bytes(R, addr, size)
        if rb is None or size != fn['size'] or not M.masked_eq(rb, fn['code'], fn['mask']):
            return rb, False, False
        return rb, True, (M.strict_exact(R, fn, addr, rb) if a.strict else True)

    seen = {}
    rows = []
    for o, fn in fns:
        key = fn['name'] if fn['bind'] != 'STB_LOCAL' else (fn['name'], fn['code'], fn['mask'])
        if key in seen:
            continue
        seen[key] = True
        cands = R['names'].get(fn['name'], [])
        st, cls, at, wrong = 'unnamed', None, None, None
        if cands:
            st = 'named_diff'
            best = None
            for addr, size in cands:
                rb, meq, ok = exact_at(fn, addr, size)
                if rb is None:
                    continue
                if ok:
                    st, at = 'exact', addr
                    break
                if meq:
                    wrong = wrong or addr
                    continue
                if best is None or abs(size - fn['size']) < abs(best[1] - fn['size']):
                    best = (addr, size, rb)
            if st != 'exact' and wrong is not None and M.norm(fn['name']) != fn['name']:
                for addr, size in R['T']['fnorm'].get(M.norm(fn['name']), []):
                    if (addr, size) not in cands and exact_at(fn, addr, size)[2]:
                        st, at = 'exact', addr
                        break
            if st != 'exact':
                if wrong is not None:
                    at = wrong
                    bad, _ = M.target_misses(R, fn, wrong, M.retail_bytes(R, wrong, fn['size']))
                    cls = 'wrong_target' if bad else 'wrong_literal'
                elif best is not None:
                    at = best[0]
                    cls = ('sizediff_' if best[1] != fn['size'] else '') + M.classify(fn['code'], best[2])
        found, found_at = None, None
        if st == 'exact':
            found, found_at = True, [hex(at)]
        elif not a.no_search:
            hits = M.find_all(R['text'], fn['code'], fn['mask'], limit=4)
            found = bool(hits)
            found_at = [hex(R['base'] + h) for h in hits] or None
        rows.append(dict(obj=os.path.basename(o), name=fn['name'], size=fn['size'], section=fn['section'],
                         status=st, cls=cls, retail=hex(at) if at else None,
                         found=found, found_at=found_at))
    if a.json:
        json.dump(rows, open(a.json, 'w'), indent=0)

    named = [r for r in rows if r['status'] != 'unnamed']
    ex = [r for r in named if r['status'] == 'exact']

    def pct(x, y):
        return 100.0 * x / y if y else 0.0

    nb = sum(r['size'] for r in named)
    eb = sum(r['size'] for r in ex)
    anyf = [r for r in rows if r['found']]
    print(f"objects funcs={len(rows)} named_in_retail={len(named)} "
          f"exact={len(ex)} ({pct(len(ex), len(named)):.1f}%) bytes {eb}/{nb} ({pct(eb, nb):.1f}%) | "
          f"found_anywhere={len(anyf)}/{len(rows)} ({pct(len(anyf), len(rows)):.1f}%)")
    c = collections.Counter(r['cls'] for r in named if r['status'] != 'exact')
    print(f"strict: {'on' if a.strict else 'off'}; wrong_target={c['wrong_target']} "
          f"wrong_literal={c['wrong_literal']}")
    retail_funcs = {v for lst in R['names'].values() for v in lst}
    rb = sum(s for _, s in retail_funcs)
    print(f"retail funcs={len(retail_funcs)} bytes={rb}; exact-matched retail bytes={eb} ({pct(eb, rb):.1f}%)")
    if not a.quiet:
        for lo, hi in ((0, 16), (16, 64), (64, 256), (256, 1024), (1024, 1 << 30)):
            sub = [r for r in named if lo <= r['size'] < hi]
            if sub:
                e2 = [r for r in sub if r['status'] == 'exact']
                print(f"  size [{lo},{hi}) named={len(sub)} exact={len(e2)} ({pct(len(e2), len(sub)):.1f}%)")
        print('  misses by class:', dict(c))


if __name__ == '__main__':
    main()
