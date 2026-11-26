#!/bin/bash
# Compile selected game objects with the int9 flags, or relink the cloned objects.
# Usage: build_linux.sh <server_srv|server|client> <object.o ...|link>
# For experiments set OBJ_DIR=/lane/diagnostics/<name> and EXTRA_FLAGS to GCC flags.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
LINUX="$HERE/../linux"
ROOT=/Volumes/Expansion/mac-ports/blackmesa-work
LANE="$ROOT/bms-r3-server"
STANDINS="$ROOT/build/standins"
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}

case "${1:-}" in
  server_srv) project=game/server; makefile=server_linux32_srv_bms.mak; suffix=_srv_server_bms ;;
  server) project=game/server; makefile=server_linux32_bms.mak; suffix=_server_bms ;;
  client) project=game/client; makefile=client_linux32_bms.mak; suffix=_client_bms ;;
  *) echo "Expected server_srv, server or client" >&2; exit 2 ;;
esac
module=$1
shift
[ "$#" -gt 0 ] || { echo "Expected object filenames or link" >&2; exit 2; }

objdir=${OBJ_DIR:-./obj_int3-i3$suffix}
. "$LINUX/standin_mounts.sh"
if [ "$1" != link ]; then
  MOUNTS+=(-v "$ROOT/int4/i386as:/i386as:ro" -e COMPILER_PATH=/i386as)
fi
docker run --rm --cpus 2 --platform linux/amd64 --name "bms-r3-server-$module-$$" \
  -v "$SRC:/workspace/src" -v "$LANE:/lane" -v "$LANE/objs:$LANE/objs" \
  -v "$LANE/linux/lib:/workspace/src/lib" -v "$LANE/linux/game:/workspace/game" \
  -v "$LINUX/image_env.sh:/image_env.sh:ro" -v "$LINUX/tu_flags.mk:/tu_flags.mk:ro" \
  -w "/workspace/src/$project" -e "OBJ_DIR=$objdir" -e "EXTRA_FLAGS=${EXTRA_FLAGS:-}" \
  "${MOUNTS[@]}" "$IMAGE" bash -ec '
    . /image_env.sh
    mak=$1
    module=$2
    shift 2
    mkdir -p "$OBJ_DIR"
    # The selected objects are rebuilt explicitly. Cloned dependency files
    # would make make scan headers for every object in the module.
    grep -v "^-include .*\\.P$" "$mak" > /tmp/bms-r3-server.mak
    args=()
    if [ "$1" = link ]; then
      # Preserve the cloned inputs and leave the linked .so in the object directory.
      for file in "$OBJ_DIR"/*.o; do args+=(-o "$file"); done
      rm -f "$OBJ_DIR/$module.so"
      args+=("$OBJ_DIR/$module.so")
    else
      for file in "$@"; do
        rm -f "$OBJ_DIR/$file"
        args+=("$OBJ_DIR/$file")
      done
    fi
    make -f /tmp/bms-r3-server.mak -f /tu_flags.mk -j2 CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
      BMS_MAK="$mak" CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr \
      OBJ_DIR="$OBJ_DIR" ARCH_FLAGS="-m32 -march=i686 -msse -mfpmath=sse" \
      BASE_CXXFLAGS=-std=gnu++11 \
      GCC_ExtraCompilerFlags="-fPIC -finline-functions -fno-tree-vectorize $EXTRA_FLAGS" \
      "${args[@]}"
  ' bash "$makefile" "$module" "$@"
