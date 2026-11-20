#!/usr/bin/env python3
"""Compare two fnmatch_named.py JSON results: functions that became exact / stopped being exact.

usage: regress.py <old.json> <new.json>
"""
import sys, json


def load(p):
    return {(r['obj'], r['name']): r['status'] for r in json.load(open(p)) if r['status'] != 'unnamed'}


a, b = load(sys.argv[1]), load(sys.argv[2])
lost = sorted(k for k in a if a[k] == 'exact' and b.get(k) != 'exact')
won = sorted(k for k in b if b[k] == 'exact' and a.get(k) != 'exact')
print(f"gained {len(won)}, lost {len(lost)}")
for k in lost:
    print('  LOST', *k)
