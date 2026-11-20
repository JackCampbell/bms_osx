#!/usr/bin/env python3
"""Compare two tu.sh JSONs of one TU: functions whose status or size changed.

usage: jcmp.py OLD.json NEW.json
"""
import json
import sys


def load(p):
    return {r['name']: r for r in json.load(open(p)) if r.get('retail')}


a, b = load(sys.argv[1]), load(sys.argv[2])
for n in sorted(set(a) | set(b)):
    x, y = a.get(n), b.get(n)
    if not x or not y or x['status'] != y['status'] or x['size'] != y['size']:
        f = lambda r: f"{r['status']}:{r['size']}" if r else '-'
        print(f'{f(x):>22} -> {f(y):<22} {n}')
