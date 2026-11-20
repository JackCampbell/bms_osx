#!/usr/bin/env python3
"""Functions that inline ConVar::GetString (they reference the "FCVAR_NEVER_AS_STRING" literal), from
cvvar.sh .s files, with their strict status from a fnmatch_named.py --json result.

usage: cvsites.py <result.json> <dir with .s>...
"""
import json
import os
import re
import sys

st = {(x['obj'][:-2], x['name']): x['status'] for x in json.load(open(sys.argv[1]))}
tot = {}
for d in sys.argv[2:]:
    for f in sorted(os.listdir(d)):
        if not f.endswith('.s'):
            continue
        tu = f[:-2]
        lines = open(os.path.join(d, f), errors='replace').read().split('\n')
        labs = set()
        for i, l in enumerate(lines):
            if l.strip() == '.string\t"FCVAR_NEVER_AS_STRING"' and i and lines[i - 1].endswith(':'):
                labs.add(lines[i - 1][:-1])
        if not labs:
            continue
        pat = re.compile(r'(%s)@GOTOFF' % '|'.join(re.escape(x) for x in labs))
        fn = None
        hits = set()
        for l in lines:
            m = re.match(r'\s*\.type\s+([^,]+),\s*@function', l)
            if m:
                fn = m.group(1)
            elif fn and pat.search(l):
                hits.add(fn)
        for h in sorted(hits):
            s = st.get((tu, h), '?')
            tot[s] = tot.get(s, 0) + 1
            print(f'{s:10s} {tu}: {h}')
print(tot)
