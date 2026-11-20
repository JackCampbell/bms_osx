#!/bin/bash
# Before/after for a headers-r2 change in another lane's tree: compiles TUs from <worktree> as is
# (base) and with this worktree's copies of <files> mounted over it (new), assembles with the i386
# scout `as` (hostas.sh), then prints tuclean.py's per-object match counts for both.
# usage: ovmeasure.sh <worktree> <projdir> <makefile> <retail.so[=map]> <outdir> "<file> ..." <basename> ...
#   files are paths relative to the tree root, e.g. "public/dt_send.cpp public/dt_send.h", or
#   "<host file>=<tree path>" pairs for files that aren't this worktree's copy
# Env: MAKSRC, CPUS, PAR (passed to hostas.sh); SKIP_BASE=1 reuses <outdir>/base.
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
ME=$(cd "$HERE/../../../.." && pwd)
W=$1; PROJ=$2; MAK=$3; RET=$4; OUT=$5; FILES=$6; shift 6
ov=""
for f in $FILES; do
  case $f in *=*) ov="$ov $f" ;; *) ov="$ov $ME/$f=$f" ;; esac
done
[ -n "${SKIP_BASE:-}" ] || "$HERE/hostas.sh" "$W" "$PROJ" "$MAK" "$OUT/base" "$@" 2>&1 | grep -E 'error|failed' | head -5
OVERLAY="$ov" "$HERE/hostas.sh" "$W" "$PROJ" "$MAK" "$OUT/new" "$@" 2>&1 | grep -E 'error|failed' | head -5
PY=$ME/devtools/bytematch/.venv-bms/bin/python
[ -x "$PY" ] || PY=python3
for v in base new; do
  echo "== $v"
  objs=(); for b in "$@"; do objs+=("$OUT/$v/$b.i386.o"); done
  "$PY" "$HERE/tuclean.py" "$RET" "${objs[@]}"
done
