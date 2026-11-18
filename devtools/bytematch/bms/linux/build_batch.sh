#!/bin/bash
# Build several VPC projects of the leak tree with one flag recipe.
# usage: build_batch.sh <variant> <proj_dir:makefile> [...]
# Env: ARCH (ARCH_FLAGS override), EXTRA (GCC_ExtraCompilerFlags), SRC (tree root, default
#      this checkout), LOGS (log dir, default $SRC/obj_logs), JOBS (make -j, default 4).
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
ARCH=${ARCH:--m32 -march=i686 -msse -mfpmath=sse}
EXTRA=${EXTRA:--fPIC -finline-functions -fno-tree-vectorize}
LOGS=${LOGS:-$SRC/obj_logs}
VAR=$1; shift
for pm in "$@"; do
  p=${pm%%:*}; m=${pm#*:}
  log="$LOGS/build_$(echo $p | tr / _)_$VAR.log"
  mkdir -p "$LOGS"
  start=$(date +%s)
  MAKEVARS="ARCH_FLAGS='$ARCH' ${MAKEVARS_EXTRA:-}" "$HERE/build_proj.sh" "$SRC" "$p" "$m" "$VAR" $EXTRA > "$log" 2>&1
  n=$(ls "$SRC/$p/obj_$VAR"/*.o 2>/dev/null | wc -l)
  errs=$(grep -cE '^make: \*\*\* ' "$log")
  echo "$p: $n objects, $errs failed TUs, $(( $(date +%s) - start ))s"
done
