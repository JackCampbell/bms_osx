#!/bin/bash
# Build objects of one VPC makefile project using FASTAS=1 by default (amd64 scout cc1plus +
# i386 scout GNU as 2.22 via COMPILER_PATH=/i386as): byte-identical code/data to the i386 image,
# ~3-4x faster. Respects CPUS (default 2) and JOBS (default 2), with lane-prefixed container name.
# usage: build_proj_fast.sh <src_root> <proj_dir> <makefile> <variant> [extra compiler flags...]
set -euo pipefail
SRC=$1; PROJ=$2; MAK=$3; VAR=$4; shift 4
EXTRA="$*"
HERE=$(cd "$(dirname "$0")" && pwd)
LIN="$HERE/../linux"
TARGET=${TARGET:-objs}
FASTAS=${FASTAS:-1}
CPUS=${CPUS:-2}
JOBS=${JOBS:-2}
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
FA=()
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  FA=(-v "$I386AS":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
fi
TAG=$(echo "$PROJ" | tr / _)
docker run --rm --platform linux/amd64 --cpus "$CPUS" --name "bms-small-${TAG}-${VAR}-$$" \
  -v "$SRC":/workspace/src \
  -v "$LIN/fake_cpuinfo":/proc/cpuinfo:ro \
  -v "$LIN/image_env.sh":/image_env.sh:ro \
  "${FA[@]+"${FA[@]}"}" \
  -w "/workspace/src/$PROJ" \
  "$IMAGE" bash -c "
    set -e
    . /image_env.sh
    cat > /tmp/objs.mak <<'EOF'
include \$(MAKEFILE_ARG)
objs: \$(OBJS)
EOF
    make -f /tmp/objs.mak MAKEFILE_ARG=$MAK -k -j$JOBS $TARGET \
      CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
      CC=gcc-4.8 CXX=g++-4.8 AR='ar crs' CCACHE= STEAM_RUNTIME_PATH=/usr \
      OBJ_DIR=./obj_$VAR \
      GCC_ExtraCompilerFlags='$EXTRA' ${MAKEVARS:-} 2>&1
  "
