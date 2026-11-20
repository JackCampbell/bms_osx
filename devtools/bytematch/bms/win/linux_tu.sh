#!/bin/bash
# Compile single Linux TUs of a render project the way bms-render-r2's tu.sh does, on the FASTAS path
# (amd64 scout gcc 4.8, i386 image's as 2.22), to check that a Windows-motivated source change leaves
# the Linux object unchanged. Objects go to <proj>/obj_<variant>/<tu>.o.
# usage: linux_tu.sh <shaderapidx9|dx9|shaderlib> <variant> <tu> [...]
# The generated makefile (git-ignored) must be in the project dir; copy it from the owner's worktree.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
RB=$SRC/devtools/bytematch/bms/linux
m=$1; V=$2; shift 2
case $m in
  shaderapidx9) P=materialsystem/shaderapidx9; M=shaderapidx9_linux32.mak ;;
  dx9) P=materialsystem/stdshaders; M=stdshader_dx9_linux32.mak ;;
  shaderlib) P=materialsystem/shaderlib; M=shaderlib_linux32.mak ;;
  *) echo "unknown module $m"; exit 1 ;;
esac
own=$(python3 "$RB/plan.py" --src "$SRC" --flags "$P" "$M")
t=""
for x in "$@"; do x=${x%.cpp}; rm -f "$SRC/$P/obj_$V/$x.o"; t="$t obj_$V/$x.o"; done
docker run --rm --platform linux/amd64 --cpus 2 --name "win-r1-ltu-$V-$$" \
  -v "$SRC":/workspace/src -v "$RB/fake_cpuinfo":/proc/cpuinfo:ro -v "$RB/image_env.sh":/image_env.sh:ro \
  -v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as \
  -w /workspace/src/$P registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 bash -c "
    set -e; . /image_env.sh
    printf 'include \$(MAKEFILE_ARG)\nobjs: \$(OBJS)\n' > /tmp/objs.mak
    make -f /tmp/objs.mak MAKEFILE_ARG=$M -k -j2 $t CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
      CC=gcc-4.8 CXX=g++-4.8 AR='ar crs' CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=./obj_$V \
      ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' BASE_CXXFLAGS=-std=gnu++11 \
      GCC_ExtraCompilerFlags='$own -fPIC -finline-functions -fno-tree-vectorize' 2>&1" | grep -E ' error:|Error ' | head -20 || true
for x in "$@"; do ls -la "$SRC/$P/obj_$V/${x%.cpp}.o"; done
