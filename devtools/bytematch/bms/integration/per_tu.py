#!/usr/bin/env python3
"""Per-TU and per-function tables from one report.py result file ($OUT/<variant>/res/<module>.json).

usage: per_tu.py RES.json OUTPREFIX
Writes OUTPREFIX.tu.tsv (object, exact, total, exact bytes, total bytes, static initializer status)
and OUTPREFIX.fn.tsv (object, retail address, size, status, name), both in retail address order,
so lanes can check each file's functions and static initializer against retail.
"""
import collections
import json
import sys


def addr(r):
    try:
        return int(r.get('retail') or '', 16)
    except ValueError:
        return 1 << 40


def main():
    rows = json.load(open(sys.argv[1]))
    out = sys.argv[2]
    by = collections.defaultdict(list)
    for r in rows:
        by[r['obj']].append(r)
    tus = sorted(by, key=lambda o: sorted(addr(r) for r in by[o])[len(by[o]) // 2])
    with open(out + '.tu.tsv', 'w') as f:
        f.write('obj\texact\ttotal\texact_bytes\ttotal_bytes\tstatic_init\n')
        for o in tus:
            rs = by[o]
            ex = [r for r in rs if r['status'] == 'exact']
            init = [r['status'] for r in rs if r['name'].startswith('_GLOBAL__sub_I_')]
            f.write('%s\t%d\t%d\t%d\t%d\t%s\n' % (o, len(ex), len(rs), sum(r['size'] for r in ex),
                                                 sum(r['size'] for r in rs), ','.join(init) or '-'))
    with open(out + '.fn.tsv', 'w') as f:
        f.write('obj\tretail\tsize\tstatus\tname\n')
        for o in tus:
            for r in sorted(by[o], key=addr):
                f.write('%s\t%s\t%d\t%s\t%s\n' % (o, r.get('retail') or '-', r['size'], r['status'], r['name']))


if __name__ == '__main__':
    main()
