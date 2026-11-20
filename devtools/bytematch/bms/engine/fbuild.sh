#!/bin/bash
# build_batch.sh + build_proj.sh for the engine makefiles, capped at 2 CPUs in a lane-named container.
# FASTAS=1 compiles in the amd64 scout image (cc1plus under Rosetta, not qemu) and assembles with the
# i386 image's as 2.22 (bms-int-4 f14808c1d; objects checked identical to the i386 image's, see
# lane-engine-r3.md session 15). Objects only; the matcher needs no link.
# usage: [FASTAS=1] [JOBS=2] [TARGET='obj_x/a.o ...'] fbuild.sh <variant> [makefile]   (default engine_linux32.mak)
set -euo pipefail
L=$(cd "$(dirname "$0")/../../../.." && pwd)
VAR=$1; MAK=${2:-engine_linux32.mak}
LIN=$L/devtools/bytematch/bms/linux
IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
MOUNTS=()
if [ "${FASTAS:-0}" = 1 ]; then
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  MOUNTS=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
mkdir -p "$L/obj_logs"
log=$L/obj_logs/build_engine_$VAR.log
start=$(date +%s)
docker run --rm --platform linux/amd64 --cpus 2 --name "engr3-$VAR-$$" \
  -v "$L":/workspace/src \
  -v "$LIN/fake_cpuinfo":/proc/cpuinfo:ro \
  -v "$LIN/image_env.sh":/image_env.sh:ro \
  "${MOUNTS[@]+"${MOUNTS[@]}"}" \
  -w /workspace/src/engine \
  "$IMAGE" bash -c "
    set -e
    . /image_env.sh
    cat > /tmp/objs.mak <<'EOF'
include \$(MAKEFILE_ARG)
objs: \$(OBJS)
EOF
    make -f /tmp/objs.mak MAKEFILE_ARG=$MAK -k -j${JOBS:-2} ${TARGET:-objs} \
      CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
      CC=gcc-4.8 CXX=g++-4.8 AR='ar crs' CCACHE= STEAM_RUNTIME_PATH=/usr \
      OBJ_DIR=./obj_$VAR \
      GCC_ExtraCompilerFlags='-fPIC -finline-functions -fno-tree-vectorize' \
      ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' BASE_CXXFLAGS=-std=gnu++11 2>&1
  " > "$log" 2>&1 || true
echo "engine/obj_$VAR: $(ls "$L/engine/obj_$VAR"/*.o 2>/dev/null | wc -l | tr -d ' ') objects, $(grep -cE '^make: \*\*\* ' "$log") failed, $(( $(date +%s) - start ))s; log $log"
