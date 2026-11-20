#!/bin/bash
# Build selected objects of one project (recipe r3, -std=gnu++11, FASTAS=1) into <proj>/obj_<var>/;
# prints compile errors.
# usage: tu.sh <var> <proj_dir> <makefile> <obj.o> [...]
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
LIN="$HERE/../linux"
V=$1; P=$2; M=$3; shift 3
t=""
for o in "$@"; do t="$t ./obj_$V/$o"; done
mkdir -p "$SRC/obj_logs"
log="$SRC/obj_logs/tu_$(echo "$P" | tr / _)_$V.log"
own=$(python3 "$LIN/plan.py" --src "$SRC" --flags "$P" "$M")
TARGET="$t" MAKEVARS="ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' BASE_CXXFLAGS=-std=${STD:-gnu++11}" \
  JOBS="${JOBS:-2}" CPUS="${CPUS:-2}" FASTAS="${FASTAS:-1}" \
  "$HERE/build_proj_fast.sh" "$SRC" "$P" "$M" "$V" $own -fPIC -finline-functions -fno-tree-vectorize > "$log" 2>&1 || true
grep -n ': error' "$log" | head -n "${ERRS:-8}" || true
