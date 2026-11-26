#!/usr/bin/env python3
"""Per-module comparison of two result dirs of report.py (adapted from int9/compare_int8.py and lost.py).

usage: compare_int9.py OLD_RES NEW_RES [--table] [module ...]      (default: every OLD_RES/*.json)

A function is a row that is not `unnamed`. Two loss checks, both reported:
  by name     a name with fewer exact rows than before (same-named file statics are counted, not merged)
  by address  a retail address that had an exact function and has none now (catches renames/moves)
A by-name loss whose retail address is still exact under another name is a rename, not a lost function.
"""
import collections, glob, json, os, sys


def load(path):
    return [r for r in json.load(open(path)) if r['status'] != 'unnamed']


def totals(rows):
    ex = [r for r in rows if r['status'] == 'exact']
    per = collections.defaultdict(lambda: [0, 0])
    for r in rows:
        per[r['obj']][0] += 1
        per[r['obj']][1] += r['status'] == 'exact'
    return dict(named=len(rows), exact=len(ex), bytes=sum(r['size'] for r in rows),
                exact_bytes=sum(r['size'] for r in ex),
                full=sum(1 for a, b in per.values() if a == b), tus=len(per))


def compare(old, new):
    def exact_by(rows, key):
        d = collections.defaultdict(list)
        for r in rows:
            if r['status'] == 'exact':
                d[r[key]].append(r)
        return d
    on, nn = exact_by(old, 'name'), exact_by(new, 'name')
    oa, na = exact_by(old, 'retail'), exact_by(new, 'retail')
    newrows = collections.defaultdict(list)
    for r in new:
        newrows[r['name']].append(r)
    lost, renamed = [], []
    for name, rs in on.items():
        n = len(rs) - len(nn.get(name, []))
        if n <= 0:
            continue
        still = {r['retail'] for r in nn.get(name, [])}
        for r in [r for r in rs if r['retail'] not in still][:n] or rs[:n]:
            now = newrows.get(name)
            status = '%s/%s' % (now[0]['status'], now[0].get('cls')) if now else 'MISSING'
            if r['retail'] in na:
                renamed.append((r, na[r['retail']][0]['name']))
            else:
                lost.append((r, status))
    gained = []
    for name, rs in nn.items():
        n = len(rs) - len(on.get(name, []))
        if n > 0:
            seen = {r['retail'] for r in on.get(name, [])}
            gained.extend([r for r in rs if r['retail'] not in seen][:n] or rs[:n])
    addr_lost = [rs[0] for a, rs in oa.items() if a not in na]
    return lost, renamed, gained, addr_lost


def main():
    args = sys.argv[1:]
    table = '--table' in args
    args = [a for a in args if a != '--table']
    od, nd = args[0], args[1]
    mods = args[2:] or sorted(os.path.basename(p)[:-5] for p in glob.glob(os.path.join(od, '*.json')))
    pct = lambda a, b: 100.0 * a / b if b else 0.0
    tl = tg = ta = 0
    if table:
        print('| module | int9 exact / named (fn %, bytes %, full TUs) | now | gained / lost by name | exact bytes |')
        print('|---|---|---|---:|---:|')
    for m in mods:
        op, np_ = os.path.join(od, m + '.json'), os.path.join(nd, m + '.json')
        if not os.path.exists(np_):
            print('=== %s: MISSING in %s' % (m, nd))
            tl += 1
            continue
        o, n = load(op), load(np_)
        so, sn = totals(o), totals(n)
        lost, renamed, gained, addr_lost = compare(o, n)
        tl += len(lost); tg += len(gained); ta += len(addr_lost)
        db = sn['exact_bytes'] - so['exact_bytes']
        fmt = lambda s: '%d / %d (%.2f%%, %.2f%% B, %d/%d)' % (
            s['exact'], s['named'], pct(s['exact'], s['named']), pct(s['exact_bytes'], s['bytes']), s['full'], s['tus'])
        changed = so != sn or lost or gained or renamed or addr_lost
        if table:
            if changed:
                print('| `%s` | %s | %s | +%d / -%d | %+d |' % (m, fmt(so), fmt(sn), len(gained), len(lost), db))
            continue
        if not changed:
            print('=== %s: unchanged %s' % (m, fmt(sn)))
            continue
        print('=== %s' % m)
        print('  old %s' % fmt(so))
        print('  new %s' % fmt(sn))
        print('  +%d / -%d by name, %d renamed, %d retail addresses lost, exact bytes %+d' % (
            len(gained), len(lost), len(renamed), len(addr_lost), db))
        for r, st in sorted(lost, key=lambda x: -x[0]['size']):
            print('  LOST %6d %-28s %s %s -> %s' % (r['size'], r['obj'], r['retail'], r['name'], st))
        for r, new_name in renamed:
            print('  RENAMED %s %s -> %s' % (r['retail'], r['name'], new_name))
        shown = {r['retail'] for r, _ in lost} | {r['retail'] for r, _ in renamed}
        for r in addr_lost:
            if r['retail'] not in shown:
                print('  ADDR-LOST %6d %-28s %s %s' % (r['size'], r['obj'], r['retail'], r['name']))
    print('TOTAL (all result files, libraries and twins included): gained %d, lost by name %d, '
          'retail addresses lost %d' % (tg, tl, ta))
    sys.exit(1 if tl or ta else 0)


if __name__ == '__main__':
    main()
