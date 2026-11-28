#!/bin/bash
# Linux i386 check for lane bms-r12-shrink: the only Linux-built file it changes is
# materialsystem/shaderapidx9/vertexshaderdx8.cpp, so compile that one object from this tree with
# integration 25's makefile, image, assembler and flags (integration/int25/linux_int25.sh) and compare it
# byte for byte with integration 25's object.
#   linux_proof.sh [out dir]     (default <lane>/linux; must not exist)
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$here/../../../../../.." && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
OUT=${1:-$B/bms-r12-shrink/linux}
HERE="$SRC/devtools/bytematch/bms/linux"
STANDINS=$B/build/standins
IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
project=materialsystem/shaderapidx9
makefile=shaderapidx9_linux32.mak
unit=vertexshaderdx8
dir=${project//\//_}_obj_int3-i3
[ ! -e "$OUT" ] || { echo "$OUT exists" >&2; exit 1; }
[ ! -e "$SRC/$project/$makefile" ] && [ ! -e "$SRC/$project/obj_int3-i3" ] || { echo "$project is not clean" >&2; exit 1; }
mkdir -p "$OUT/lib" "$OUT/game" "$OUT/objs/$dir"
cleanup() { rm -f "$SRC/$project/$makefile" "$SRC/$project/obj_int3-i3"; }
trap cleanup EXIT
cp -p "$B/worktrees/bms-int-13/$project/$makefile" "$SRC/$project/$makefile"
ln -s "$OUT/objs/$dir" "$SRC/$project/obj_int3-i3"

cat > "$OUT/compile.sh" <<EOF
set -eu
. /image_env.sh
cd /workspace/src/$project
make -f $makefile -f /tu_flags.mk CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 BMS_MAK=$makefile \\
  CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=./obj_int3-i3 \\
  ARCH_FLAGS="-m32 -march=i686 -msse -mfpmath=sse" BASE_CXXFLAGS="-std=gnu++11" \\
  GCC_ExtraCompilerFlags="-fPIC -finline-functions -fno-tree-vectorize" "./obj_int3-i3/$unit.o" < /dev/null
EOF

. "$HERE/standin_mounts.sh"
docker run --rm --platform linux/amd64 --cpus 2 --name "bms-r12-shrink-linux-$$" \
  -v "$SRC":/workspace/src -v "$OUT/lib":/workspace/src/lib -v "$OUT/game":/workspace/game -v "$OUT":/out \
  "${MOUNTS[@]}" -v "$OUT/objs:$OUT/objs" \
  -v "$HERE/image_env.sh":/image_env.sh:ro -v "$HERE/tu_flags.mk":/tu_flags.mk:ro \
  -v "$B/int4/i386as":/i386as:ro -e COMPILER_PATH=/i386as \
  "$IMAGE" bash /out/compile.sh > "$OUT/compile.log" 2>&1 || { tail -30 "$OUT/compile.log"; exit 1; }

new=$OUT/objs/$dir/$unit.o
old=$B/int25/linux/objs/$dir/$unit.o
verdict=DIFFERS; rc=1
if cmp -s "$old" "$new"; then verdict=identical; rc=0; fi
echo "$verdict $dir/$unit.o int25 $(shasum "$old" | cut -d' ' -f1) here $(shasum "$new" | cut -d' ' -f1) $(stat -f %z "$new") bytes" | tee "$OUT/result.txt"
exit $rc
