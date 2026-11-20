#!/bin/bash
# mrun.sh <src.cpp> <method> <variants.py> <retail-mangled> [outdir]: one whole-file model per variant (xbgen.py
# --replace), compiled with ../model.sh, each scored with mcmp.py on the retail-named function (best first).
# <retail-mangled> may be a comma-separated list; the sum of differing lines is printed first.
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../../.." && pwd)
PY=$TREE/devtools/bytematch/.venv-bms/bin/python
src=$1 method=$2 vfile=$3 rname=$4
out=${5:-$HERE/runs/$(basename "$vfile" .py)}
rm -rf "$out"; mkdir -p "$out"
files=$(python3 "$HERE/xbgen.py" "$src" "$out/v.cpp" "$method" "$vfile" --replace) || exit 1
JOBS=${JOBS:-3} "$HERE/../model.sh" $files > /dev/null
for f in $files; do
  o=${f%.cpp}.o
  if [ ! -s "$o" ]; then echo "FAIL $(basename "$f")"; grep -m3 error "${f%.cpp}.err"; continue; fi
  tot=0; line=""
  for r in ${rname//,/ }; do
    res=$("$PY" "$HERE/mcmp.py" "$o" "$r" "^${r}\$")
    n=$(echo "$res" | awk '{print $1}'); tot=$((tot + ${n:-9999}))
    line="$line | $(echo "$res" | awk '{print $1"/"$4"/"$6}' | tr -d ')')"
  done
  printf '%-10s %6d %s\n' "$(basename "$o" .o)" "$tot" "$line"
done | sort -k2 -n
