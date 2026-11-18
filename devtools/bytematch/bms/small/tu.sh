#!/bin/bash
# Build selected objects of one project (recipe r3, -std=gnu++0x) into <proj>/obj_<var>/;
# prints compile errors.
# usage: tu.sh <var> <proj_dir> <makefile> <obj.o> [...]
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
V=$1; P=$2; M=$3; shift 3
t=""
for o in "$@"; do t="$t ./obj_$V/$o"; done
mkdir -p "$SRC/obj_logs"
log="$SRC/obj_logs/tu_$(echo "$P" | tr / _)_$V.log"
TARGET="$t" MAKEVARS="ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' BASE_CXXFLAGS=-std=gnu++0x" \
  "$HERE/../linux/build_proj.sh" "$SRC" "$P" "$M" "$V" -fPIC -finline-functions -fno-tree-vectorize > "$log" 2>&1
grep -n ': error' "$log" | head -${ERRS:-8}
