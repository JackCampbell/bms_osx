#!/usr/bin/env python3
"""Per-object breakdown of fnmatch_named.py JSON results.

usage: tus.py [-v] res/<var>_<module>.json ...
  Prints full TUs per module and, for each object with misses, named/exact counts.
  -v also lists the missed functions (size, class).
"""
import sys, json, collections


def main():
    args = sys.argv[1:]
    verbose = '-v' in args
    args = [a for a in args if a != '-v']
    for p in args:
        d = json.load(open(p))
        per = collections.defaultdict(list)
        for r in d:
            if r['status'] != 'unnamed':
                per[r['obj']].append(r)
        full = [o for o, rs in per.items() if all(r['status'] == 'exact' for r in rs)]
        name = p.rsplit('/', 1)[-1].replace('.json', '')
        print(f"== {name}: full TUs {len(full)}/{len(per)}")
        for o, rs in sorted(per.items()):
            miss = [r for r in rs if r['status'] != 'exact']
            if not miss:
                continue
            mb = sum(r['size'] for r in miss)
            print(f"  {o:40} {len(rs) - len(miss):4}/{len(rs):<4} missing {mb} B")
            if verbose:
                for r in sorted(miss, key=lambda r: -r['size']):
                    print(f"      {r['size']:6} {r['cls'] or '':22} {r['name']}")


if __name__ == '__main__':
    main()
