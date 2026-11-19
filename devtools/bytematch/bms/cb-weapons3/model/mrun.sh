#!/bin/bash
# mrun.sh <src.cpp> <method> <variants.py> <retail-mangled> [outdir]: one whole-file model per variant (xbgen.py
# --replace), compiled with ../model.sh, each scored with mcmp.py on the retail-named function (best first).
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
  printf '%-8s ' "$(basename "$o" .o)"
  "$PY" "$HERE/mcmp.py" "$o" "$rname" "^${rname}\$"
done | sort -k2 -n
