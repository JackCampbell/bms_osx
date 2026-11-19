#!/bin/bash
# Compile some vphysics/ivp TUs with a build variant's compile lines (tutry.sh, i386 image) into
# obj_logs/vp/<tag>/, match them against retail vphysics_srv.so and compare per object with the
# variant's result JSON (obj_logs/res/<base>_{ivp,vphysics}.json).
# usage: vptry.sh <base variant> <tag> <src rel path>...   (e.g. ivp/ivp_intern/ivp_friction.cxx)
# Env: JOBS (parallel compiles, default 3).
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"
B=$1; T=$2; shift 2
OUT=obj_logs/vp/$T; mkdir -p "$OUT"
PY=devtools/bytematch/.venv-bms/bin/python
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/vphysics_srv.so
n=0
for s in "$@"; do
  log=$(grep -l -m1 -- "-c /workspace/src/$s " obj_logs/build_*_"$B".log | head -1)
  [ -n "$log" ] || { echo "no compile line for $s" >&2; continue; }
  o=$(basename "${s%.*}").o
  ( devtools/bytematch/bms/small/tutry.sh "$log" "$s" "$OUT/$o" > "$OUT/${o%.o}.txt" 2>&1
    grep -q ": error" "$OUT/${o%.o}.txt" && { echo "== $s"; grep ": error" "$OUT/${o%.o}.txt" | head -5; } ) &
  n=$((n+1)); [ $((n % ${JOBS:-3})) -eq 0 ] && wait
done
wait
$PY devtools/bytematch/bms/linux/fnmatch_named.py --quiet --no-search --json "$OUT/res.json" "$R" "$OUT" > /dev/null
$PY - "$OUT/res.json" obj_logs/res/"$B"_ivp.json obj_logs/res/"$B"_vphysics.json <<'EOF'
import json, sys, collections
new = json.load(open(sys.argv[1]))
base = []
for p in sys.argv[2:]:
    try: base += json.load(open(p))
    except FileNotFoundError: pass
objs = {f['obj'] for f in new}
bst = {(f['obj'], f['name']): f['status'] for f in base if f['obj'] in objs}
tot = collections.Counter()
for o in sorted(objs):
    nf = [f for f in new if f['obj'] == o and f['status'] != 'unnamed']
    ne = sum(f['status'] == 'exact' for f in nf)
    bf = [k for k in bst if k[0] == o and bst[k] != 'unnamed']
    be = sum(bst[k] == 'exact' for k in bf)
    gain = [f['name'] for f in nf if f['status'] == 'exact' and bst.get((o, f['name'])) != 'exact']
    lost = [f['name'] for f in nf if f['status'] != 'exact' and bst.get((o, f['name'])) == 'exact']
    print(f"{o:40s} {be}/{len(bf)} -> {ne}/{len(nf)}")
    for g in gain: print("   +", g)
    for l in lost: print("   -", l)
    tot['b'] += be; tot['n'] += ne
print(f"total exact {tot['b']} -> {tot['n']} ({tot['n'] - tot['b']:+d})")
EOF
