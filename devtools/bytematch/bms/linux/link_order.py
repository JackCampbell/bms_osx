#!/usr/bin/env python3
"""Infer retail .text object order from exact matches and compare with a makefile's CPPFILES order.

usage: link_order.py <result.json> <project.mak>
Uses only functions in plain .text (not .text.unlikely/.startup or COMDAT .text.* groups).
"""
import sys, json, re, collections, os


def main():
    rows = json.load(open(sys.argv[1]))
    mak = open(sys.argv[2]).read()
    files = re.search(r'CPPFILES=\s*\\\n(.*?)\n\n', mak, re.S).group(1)
    order = [os.path.splitext(os.path.basename(l.strip().rstrip('\\').strip()))[0] + '.o'
             for l in files.splitlines() if l.strip().rstrip('\\').strip()]
    addrs = collections.defaultdict(list)
    for r in rows:
        if r['status'] == 'exact' and r['section'] == '.text':
            addrs[r['obj']].append(int(r['retail'], 16))
    seen = sorted(((min(v), k) for k, v in addrs.items()))
    retail_order = [k for _, k in seen]
    vpc = [o for o in order if o in addrs]
    # longest increasing subsequence of VPC positions along retail order
    pos = {o: i for i, o in enumerate(vpc)}
    seq = [pos[o] for o in retail_order if o in pos]
    import bisect
    tails = []
    for x in seq:
        i = bisect.bisect_left(tails, x)
        tails[i:i + 1] = [x]
    print(f"objects placed: {len(retail_order)}; in VPC order (LIS): {len(tails)}/{len(seq)}")
    print('retail order:', ' '.join(retail_order[:40]))
    print('VPC order   :', ' '.join(vpc[:40]))


if __name__ == '__main__':
    main()
