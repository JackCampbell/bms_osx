#!/bin/bash
# Build the objects of one VPC-generated makefile project inside the Steam Runtime
# scout SDK image with the retail gcc-4.8 (SteamRT 4.8.4-1ubuntu15~12.04+steamrt1.2+srt2).
#
# usage: build_proj.sh <src_root> <proj_dir> <makefile> <variant> [extra compiler flags...]
#   src_root  host path of the tree, mounted at /workspace/src (Crowbar's build root)
#   proj_dir  project dir relative to src root (e.g. tier0)
#   makefile  generated makefile name (e.g. tier0_linux32.mak)
#   variant   object dir suffix; objects end up in <proj_dir>/obj_<variant>/
# Env: IMAGE (default scout/sdk/i386:0.20221019.0, whose libgcc_eh matches retail), TARGET (make target, default objects only),
#      MAKEVARS (extra make variable assignments), JOBS (make -j, default 4).
set -euo pipefail
SRC=$1; PROJ=$2; MAK=$3; VAR=$4; shift 4
EXTRA="$*"
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
HERE=$(cd "$(dirname "$0")" && pwd)
TARGET=${TARGET:-objs}
FASTAS_ARGS=()
if [ "${FASTAS:-1}" = 1 ]; then
  I386AS="${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}"
  [ -x "$I386AS/as" ] || { echo "FASTAS=1: missing $I386AS/as" >&2; exit 1; }
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  FASTAS_ARGS=(-v "$I386AS:/i386as:ro" -e COMPILER_PATH=/i386as)
fi
docker run --rm --cpus "${CPUS:-2}" --name bms-rgb-$(basename "$PROJ")-$VAR-$$ --platform linux/amd64 \
  -v "$SRC":/workspace/src \
  -v "$HERE/fake_cpuinfo":/proc/cpuinfo:ro \
  -v "$HERE/image_env.sh":/image_env.sh:ro \
  "${FASTAS_ARGS[@]}" \
  -w /workspace/src/$PROJ \
  "$IMAGE" bash -c "
    set -e
    . /image_env.sh
    cat > /tmp/objs.mak <<'EOF'
include \$(MAKEFILE_ARG)
objs: \$(OBJS)
EOF
    make -f /tmp/objs.mak MAKEFILE_ARG=$MAK -k -j${JOBS:-4} $TARGET \
      CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
      CC=gcc-4.8 CXX=g++-4.8 AR='ar crs' CCACHE= STEAM_RUNTIME_PATH=/usr \
      OBJ_DIR=./obj_$VAR \
      GCC_ExtraCompilerFlags='$EXTRA' ${MAKEVARS:-} 2>&1
  "
