#!/bin/bash
# Build selected server TUs and relink against this lane's integration 9 clones.
# Prepare the obj_int3-i3* symlinks and seed-lib before running this script.
# Usage: build_xen.sh {server|server_srv} {compile <basename>...|link}
set -euo pipefail
HERE=$(cd "$(dirname "$0")/../linux" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
OUT=${OUT:-/Volumes/Expansion/mac-ports/blackmesa-work/bms-r3-xen}
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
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
OBJDIR="./obj_int3-i3${SUFFIX}_server_bms"
[ -d "$SRC/game/server/$OBJDIR" ]
[ -f "$SRC/game/server/$MAK" ]
[ -d "$OUT/seed-lib/public/linux32" ]
mkdir -p "$OUT/game"
. "$HERE/standin_mounts.sh"
MOUNTS+=(-v "$OUT/objs:$OUT/objs" -v "$OUT/game:/workspace/game"
         -v "$OUT/seed-lib:/workspace/src/lib:ro" -v "$HERE/image_env.sh:/image_env.sh:ro")
if [ "$MODE" = compile ]; then
    IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
    MOUNTS+=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}:/i386as:ro"
             -e COMPILER_PATH=/i386as)
fi
docker run --rm --platform linux/amd64 --cpus 2 --name "bms-r3-xen-$MODULE-$MODE-$$" \
    -v "$SRC:/workspace/src" "${MOUNTS[@]}" -w /workspace/src/game/server \
    "$IMAGE" bash -c '
set -euo pipefail
. /image_env.sh
mak=$1
objdir=$2
module=$3
mode=$4
shift 4
# Dependencies in the clone predate this checkout. The caller selects every
# affected TU, and the compiler still reads the current headers.
sed "/^-include .*\\.P$/d" "$mak" > /tmp/xen.mak
args=(-f /tmp/xen.mak -B -j2 CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1
      CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr "OBJ_DIR=$objdir"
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
        # The clone predates the worktree and VPC makefiles. Treat the cached
        # objects as explicit inputs after compiling the changed TUs.
        cached=()
        for object in "$objdir"/*.o; do cached+=(-o "$object"); done
        # The matcher needs .symtab and code. Skip DWARF during the link.
        make "${args[@]}" "${cached[@]}" GCC_ExtraLinkerFlags=-Wl,--strip-debug \
            "../../../game/bms/bin/$module.so"
        ;;
    *) echo "Expected compile or link, got $mode" >&2; exit 2 ;;
esac
' bash "$MAK" "$OBJDIR" "$MODULE" "$MODE" "$@"
