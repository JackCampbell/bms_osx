#!/usr/bin/env python3
# Compare two tumatch.py --json results: functions that stopped or started matching.
# usage: tucmp.py OLD.json NEW.json
import json
import sys


def exact(path):
    d = json.load(open(path))
    out = {}
    for tu, rec in d['tus'].items():
        for f in rec['funcs']:
            out[(tu, f['name'])] = f['status'] == 'exact'
    return d['total'], out


ot, old = exact(sys.argv[1])
nt, new = exact(sys.argv[2])
lost = sorted(k for k, v in old.items() if v and not new.get(k))
won = sorted(k for k, v in new.items() if v and not old.get(k))
for tu, name in lost:
    print('LOST', tu, name)
for tu, name in won:
    print('WON ', tu, name)
print('old', ot)
print('new', nt)
