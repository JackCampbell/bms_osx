#!/bin/bash
# Call-target counts that differ between ours and retail for one function (ignores order).
# usage: callbag.sh <tu basename> <mangled name>
HERE=$(cd "$(dirname "$0")" && pwd)
N=100000 "$HERE/../../.venv-bms/bin/python" "$HERE/calls.py" "$1" "$2" | python3 -c '
import collections, sys
L = sys.stdin.read().splitlines()[3:-1]
o, r = collections.Counter(), collections.Counter()
for l in L:
    t, s = l[:1], l[1:]
    if t in " -": o[s] += 1
    if t in " +": r[s] += 1
for k in sorted(set(o) | set(r)):
    if o[k] != r[k]: print("%-60s ours %d retail %d" % (k, o[k], r[k]))
'
