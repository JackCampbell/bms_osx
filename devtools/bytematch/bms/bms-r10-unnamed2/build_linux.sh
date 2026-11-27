#!/bin/bash
# Compile selected objects or relink cloned int14 objects for this lane only.
# Usage: build_linux.sh <module> <object.o ...|link>
# OUT is locked to /Volumes/Expansion/mac-ports/blackmesa-work/bms-r10-unnamed2.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
LINUX="$HERE/../linux"
ROOT=/Volumes/Expansion/mac-ports/blackmesa-work
LANE="$ROOT/bms-r10-unnamed2"
STANDINS="$ROOT/build/standins"
OUT="$LANE"
case "$OUT" in
  "$LANE") ;;
  *) echo "refusing to build outside $LANE: OUT=$OUT" >&2; exit 1 ;;
esac

# id -> projdir makefile suffix (from int14 plan.tsv / modules.tsv)
case "${1:-}" in
  client) project=game/client; makefile=client_linux32_bms.mak; suffix=_client_bms ;;
  server_srv) project=game/server; makefile=server_linux32_srv_bms.mak; suffix=_srv_server_bms ;;
  server) project=game/server; makefile=server_linux32_bms.mak; suffix=_server_bms ;;
  engine) project=engine; makefile=engine_linux32.mak; suffix= ;;
  engine_srv) project=engine; makefile=engine_linux32_srv.mak; suffix=_srv ;;
  GameUI) project=gameui; makefile=GameUI_linux32.mak; suffix= ;;
  dedicated) project=dedicated; makefile=dedicated_linux32.mak; suffix= ;;
  *) echo "Expected client|server_srv|server|engine|engine_srv|GameUI|dedicated" >&2; exit 2 ;;
esac
module=$1
shift
[ "$#" -gt 0 ] || { echo "Expected object filenames or link" >&2; exit 2; }

objdir=${OBJ_DIR:-./obj_int3-i3$suffix}
JOBS=${JOBS:-2}
CPUS=${CPUS:-2}
[ "$CPUS" = 2 ] && [ "$JOBS" -ge 1 ] && [ "$JOBS" -le 3 ] || { echo "CPUS must be 2 and JOBS 1..3" >&2; exit 1; }

IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
. "$LINUX/standin_mounts.sh"
if [ "$1" != link ]; then
  MOUNTS+=(-v "$ROOT/int4/i386as:/i386as:ro" -e COMPILER_PATH=/i386as)
else
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
fi
mkdir -p "$LANE/int3-i3/lib" "$LANE/int3-i3/game" "$LANE/int3-i3/logs"
docker run --rm --cpus "$CPUS" --platform linux/amd64 --name "bms-r10-unnamed2-$module-$$" \
  -v "$SRC:/workspace/src" -v "$LANE:/lane" -v "$LANE/objs:$LANE/objs" \
  -v "$LANE/int3-i3/lib:/workspace/src/lib" -v "$LANE/int3-i3/game:/workspace/game" \
  -v "$LINUX/image_env.sh:/image_env.sh:ro" -v "$LINUX/tu_flags.mk:/tu_flags.mk:ro" \
  -w "/workspace/src/$project" -e "OBJ_DIR=$objdir" -e "EXTRA_FLAGS=${EXTRA_FLAGS:-}" \
  -e "JOBS=$JOBS" \
  "${MOUNTS[@]}" "$IMAGE" bash -ec '
    . /image_env.sh
    mak=$1
    module=$2
    shift 2
    mkdir -p "$OBJ_DIR"
    grep -v "^-include .*\\.P$" "$mak" > /tmp/bms-r10-unnamed2.mak
    args=()
    if [ "$1" = link ]; then
      for file in "$OBJ_DIR"/*.o; do args+=(-o "$file"); done
      rm -f "$OBJ_DIR/$module.so"
      args+=("$OBJ_DIR/$module.so")
    else
      for file in "$@"; do
        rm -f "$OBJ_DIR/$file"
        args+=("$OBJ_DIR/$file")
      done
    fi
    make -f /tmp/bms-r10-unnamed2.mak -f /tu_flags.mk -j"$JOBS" CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
      BMS_MAK="$mak" CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr \
      OBJ_DIR="$OBJ_DIR" ARCH_FLAGS="-m32 -march=i686 -msse -mfpmath=sse" \
      BASE_CXXFLAGS=-std=gnu++11 \
      GCC_ExtraCompilerFlags="-fPIC -finline-functions -fno-tree-vectorize $EXTRA_FLAGS" \
      "${args[@]}"
  ' bash "$makefile" "$module" "$@"
