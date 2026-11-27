#!/bin/bash
# Compile selected server TUs or relink against this lane's integration 14 clones.
# Usage: build.sh {server|server_srv} {compile <basename>...|link}
set -euo pipefail
HERE=$(cd "$(dirname "$0")/../linux" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
OUT=${OUT:-/Volumes/Expansion/mac-ports/blackmesa-work/bms-r10-crowbar-npc}
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
case "$OUT" in
  /Volumes/Expansion/mac-ports/blackmesa-work/bms-r10-crowbar-npc) ;;
  *) echo "refusing to build outside bms-r10-crowbar-npc: OUT=$OUT" >&2; exit 1 ;;
esac
case ${1:-} in
    server) SUFFIX= ;;
    server_srv) SUFFIX=_srv ;;
    *) echo 'Expected server or server_srv' >&2; exit 2 ;;
esac
MODULE=$1
shift
MODE=${1:?Expected compile or link}
shift
MAK="server_linux32${SUFFIX}_bms.mak"
OBJNAME="obj_int3-i3${SUFFIX}_server_bms"
OBJDIR="./$OBJNAME"
TARGET="$OUT/objs/game_server_$OBJNAME"
mkdir -p "$TARGET"
ln -sfn "$TARGET" "$SRC/game/server/$OBJNAME"
[ -f "$SRC/game/server/$MAK" ]
mkdir -p "$OUT/game" "$OUT/logs"
. "$HERE/standin_mounts.sh"
MOUNTS+=(-v "$OUT/objs:$OUT/objs" -v "$OUT/game:/workspace/game"
         -v "$HERE/image_env.sh:/image_env.sh:ro" -v "$HERE/tu_flags.mk:/tu_flags.mk:ro")
if [ -d "$OUT/lib" ]; then
  MOUNTS+=(-v "$OUT/lib:/workspace/src/lib")
elif [ -d /Volumes/Expansion/mac-ports/blackmesa-work/int14/int3-i3/lib ]; then
  MOUNTS+=(-v "/Volumes/Expansion/mac-ports/blackmesa-work/int14/int3-i3/lib:/workspace/src/lib:ro")
fi
if [ "$MODE" = compile ]; then
    IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
    MOUNTS+=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}:/i386as:ro"
             -e COMPILER_PATH=/i386as)
    # Drop hardlinks to int14 objects before make writes the replacements.
    for name in "$@"; do
        rm -f "$TARGET/${name%.cpp}.o"
    done
fi
docker run --rm --platform linux/amd64 --cpus 2 --name "bms-r10-crowbar-npc-$MODULE-$MODE-$$" \
    -v "$SRC:/workspace/src" "${MOUNTS[@]}" -w /workspace/src/game/server \
    "$IMAGE" bash -c '
set -euo pipefail
. /image_env.sh
mak=$1
objdir=$2
module=$3
mode=$4
shift 4
sed "/^-include .*\\.P$/d" "$mak" > /tmp/r10.mak
args=(-f /tmp/r10.mak -f /tu_flags.mk -B -j2 CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1
      BMS_MAK="$mak" CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr "OBJ_DIR=$objdir"
      "ARCH_FLAGS=-m32 -march=i686 -msse -mfpmath=sse" BASE_CXXFLAGS=-std=gnu++11
      "GCC_ExtraCompilerFlags=-fPIC -finline-functions -fno-tree-vectorize")
case $mode in
    compile)
        [ "$#" -gt 0 ]
        targets=()
        for name in "$@"; do targets+=("$objdir/${name%.cpp}.o"); done
        make "${args[@]}" "${targets[@]}"
        ;;
    link)
        cached=()
        for object in "$objdir"/*.o; do cached+=(-o "$object"); done
        make "${args[@]}" "${cached[@]}" GCC_ExtraLinkerFlags=-Wl,--strip-debug \
            "../../../game/bms/bin/$module.so"
        ;;
    *) echo "Expected compile or link, got $mode" >&2; exit 2 ;;
esac
' bash "$MAK" "$OBJDIR" "$MODULE" "$MODE" "$@"
