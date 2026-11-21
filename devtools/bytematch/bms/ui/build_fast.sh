#!/bin/bash
# Build several VPC projects of the UI lane with FASTAS=1 (amd64 scout cc1plus + i386 scout as 2.22),
# 2-CPU cap, and ui-r2- container names. Byte-identical code/data to the i386 image, ~3-4x faster.
# usage: build_fast.sh <variant> <proj_dir:makefile> [...]
# Env: ARCH, EXTRA, STD (default gnu++11), SRC, LOGS, JOBS (default 2), CPUS (default 2), FASTAS (default 1).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
LIN="$HERE/../linux"
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
ARCH=${ARCH:--m32 -march=i686 -msse -mfpmath=sse}
EXTRA=${EXTRA:--fPIC -finline-functions -fno-tree-vectorize}
LOGS=${LOGS:-$SRC/obj_logs}
JOBS=${JOBS:-2}
CPUS=${CPUS:-2}
FASTAS=${FASTAS:-1}
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
FA=()
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  FA=(-v "$I386AS":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
fi
VAR=$1; shift
mkdir -p "$LOGS"
for pm in "$@"; do
  p=${pm%%:*}; m=${pm#*:}
  tag=$(echo "$p" | tr / _)
  log="$LOGS/build_${tag}_$VAR.log"
  start=$(date +%s)
  own=$(python3 "$LIN/plan.py" --src "$SRC" --flags "$p" "$m")
  docker run --rm --platform linux/amd64 --cpus "$CPUS" --name "ui-r2-${tag}-${VAR}-$$" \
    -v "$SRC":/workspace/src \
    -v "$LIN/fake_cpuinfo":/proc/cpuinfo:ro \
    -v "$LIN/image_env.sh":/image_env.sh:ro \
    "${FA[@]+"${FA[@]}"}" \
    -w "/workspace/src/$p" \
    "$IMAGE" bash -c "
      set -e
      . /image_env.sh
      cat > /tmp/objs.mak <<'EOF'
include \$(MAKEFILE_ARG)
objs: \$(OBJS)
EOF
      make -f /tmp/objs.mak MAKEFILE_ARG=$m -k -j$JOBS objs \
        CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
        CC=gcc-4.8 CXX=g++-4.8 AR='ar crs' CCACHE= STEAM_RUNTIME_PATH=/usr \
        OBJ_DIR=./obj_$VAR \
        GCC_ExtraCompilerFlags='$own $EXTRA' ARCH_FLAGS='$ARCH' BASE_CXXFLAGS=-std=${STD:-gnu++11} ${MAKEVARS_EXTRA:-} 2>&1
    " > "$log" 2>&1 || true
  n=$(ls "$SRC/$p/obj_$VAR"/*.o 2>/dev/null | wc -l | tr -d ' ')
  errs=$(grep -cE '^make: \*\*\* ' "$log" || true)
  echo "$p: $n objects, $errs failed TUs, $(( $(date +%s) - start ))s"
done
