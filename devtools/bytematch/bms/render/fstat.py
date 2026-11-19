#!/usr/bin/env python3
"""Print status rows of matching functions from result jsons side by side.
usage: fstat.py <regex> <json> [<json> ...]"""
import json, re, sys
pat = re.compile(sys.argv[1])
rows = [{r['name']: r for r in json.load(open(j))} for j in sys.argv[2:]]
for n in sorted(set().union(*rows)):
    if pat.search(n):
        print(n[:80], ' | '.join(f"{r[n]['status']} {r[n]['size']}" if n in r else '-' for r in rows))
