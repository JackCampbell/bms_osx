#!/usr/bin/env python3
"""The UI lane's function matcher: linux/fnmatch_named.py's strict metric plus the addresses of
name-independent hits (found_at), which coverage.py, check.sh, gaps.py and unwritten.py read.

usage: fnmatch_named.py [--json out.json] [--quiet] [--retail-map MAP [--min-conf C]] [--no-strict]
                        <retail.so> <obj.o|dir> [...]

Retail names come from its .symtab/.dynsym and, for stripped modules, from --retail-map:
symbols/out/<build>/<mod>.lnx.map (with confidence; --min-conf 0.9 keeps the high tier) or
<mod>.lnx.retail.map. A function is exact when strict_exact() holds at a same-named retail address:
masked bytes equal, every call/jump/GOT target names the same symbol (map names count as targets at the
high tier only) and every string or constant it reads has retail's bytes. Masked-equal functions that
fail the target or literal test are wrong_target / wrong_literal misses (still found). --no-strict
gives the old masked-bytes-only count, for the switch commit.

found - masked pattern found somewhere in retail .text (name-independent); found_at lists up to four
        hit addresses (the exact address when exact).

The matcher module is linux/fnmatch_named.py next to this directory once it has strict_exact(), else
$FNMATCH_LINUX (default: the bms-symbols-r3 347a25f2 copy in ui-r2-scratch/strict/).
"""
import os, sys, json, collections, argparse, importlib.util

_HERE = os.path.dirname(os.path.abspath(__file__))
_DEFAULT = '/Volumes/Storage/sco/bms-survey/ui-r2-scratch/strict/fnmatch_named.py'


def _load_matcher():
    for path in (os.path.join(_HERE, '..', 'linux', 'fnmatch_named.py'),
                 os.environ.get('FNMATCH_LINUX', _DEFAULT)):
        if not os.path.exists(path):
            continue
        spec = importlib.util.spec_from_file_location('fnmatch_strict', path)
        m = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(m)
        if hasattr(m, 'strict_exact'):
            return m
    sys.exit('fnmatch_named.py: no matcher with strict_exact() found; set FNMATCH_LINUX')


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
        """(retail bytes or None, masked-equal, strict-exact) at one retail address."""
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
                # clone and __tcf numbers are per unit: the same-named retail copy can be another unit's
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
    nb = sum(r['size'] for r in named); eb = sum(r['size'] for r in ex)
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
        per = collections.defaultdict(lambda: [0, 0, 0, 0])
        for r in named:
            p = per[r['obj']]
            p[0] += 1; p[2] += r['size']
            if r['status'] == 'exact':
                p[1] += 1; p[3] += r['size']
        full = sum(1 for p in per.values() if p[0] == p[1])
        print(f"  objects with every named function exact: {full}/{len(per)}")


if __name__ == '__main__':
    main()
