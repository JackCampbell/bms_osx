#!/usr/bin/env python3
"""List functions exact in an earlier render.sh/tu.sh result json but not in a later one
(matched by object and symbol, and by retail address). usage: regress.py old.json new.json"""
import sys, json
old, new = (json.load(open(p)) for p in sys.argv[1:3])
ex_name = {(x['obj'], x['name']) for x in new if x['status'] == 'exact'}
ex_addr = {x['retail'] for x in new if x['status'] == 'exact' and x['retail']}
bad = [x for x in old if x['status'] == 'exact' and (x['obj'], x['name']) not in ex_name
       and x['retail'] not in ex_addr]
for x in bad:
    print(f"{x['obj']:32} {x['size']:6} {x['retail']} {x['name'][:90]}")
print(f"{len(bad)} regressions")
