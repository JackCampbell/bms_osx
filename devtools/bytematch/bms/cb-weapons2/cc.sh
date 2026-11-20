#!/bin/bash
# Compile single server TUs with game/server/server_linux32_bms.mak (recipe r3) in a one-shot
# scout container (docker run --rm, 2 CPUs).
# usage: cc.sh <file.cpp|basename> [...]     objects go to game/server/obj_$VAR/<basename>.o
# Env: VAR (default cbw2), JOBS (default 2), CPUS (default 2), EXTRA (extra compiler flags),
#      FASTAS (default 1: amd64 gcc + i386 as via COMPILER_PATH; 0 = full i386 image).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
VAR=${VAR:-cbw2}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
FASTMOUNTS=()
if [ "${FASTAS:-1}" = 1 ]; then
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  FASTMOUNTS=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
run() {
  docker run --rm --name "bms-cbw2-cc-$$-$RANDOM" --cpus "${CPUS:-2}" --platform linux/amd64 \
    -v "$TREE":/workspace/src -v "$TREE/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro \
    ${FASTMOUNTS[@]+"${FASTMOUNTS[@]}"} \
    -w /workspace/src/game/server "$IMAGE" bash -c "printf 'include \$(MAKEFILE_ARG)\nobjs: \$(OBJS)\n' > /tmp/objs.mak; $1"
}
if [ -n "${PROBE:-}" ]; then
  # PROBE=file.cpp (path relative to the tree): -fsyntax-only with the flags of weapon_crowbar.o;
  # PROBE_OBJ=1 writes game/server/obj_probe/<basename>.o instead
  out='-fsyntax-only'
  [ -n "${PROBE_OBJ:-}" ] && out="-o /workspace/src/game/server/obj_probe/$(basename "$PROBE" .cpp).o" && mkdir -p "$TREE/game/server/obj_probe"
  run "cmd=\$(make -f /tmp/objs.mak MAKEFILE_ARG=server_linux32_bms.mak -B -n CFG=release \
    VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=./obj_probe \
    ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' GCC_ExtraCompilerFlags='-fPIC -finline-functions -fno-tree-vectorize' BASE_CXXFLAGS='${STD:--std=gnu++11}' \
    ./obj_probe/weapon_crowbar.o | grep -o 'g++-4.8 .*' | sed -e 's| -o [^ ]*| $out|' -e 's| -MMD.*-MT [^ ]*||' \
    -e 's|-c /workspace/src/game/server/../../game/shared/bms/weapon_crowbar.cpp|-c /workspace/src/$PROBE|'); eval \$cmd" 2>&1 \
    | grep -E 'error|static assertion|note: ' | head -${LINES_MAX:-40}
  exit 0
fi
targets=()
for f in "$@"; do b=$(basename "$f" .cpp); targets+=("./obj_$VAR/$b.o"); done
run "make -f /tmp/objs.mak MAKEFILE_ARG=server_linux32_bms.mak -B -k -j${JOBS:-2} \
  CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 CC=gcc-4.8 CXX=g++-4.8 AR='ar crs' CCACHE= \
  STEAM_RUNTIME_PATH=/usr OBJ_DIR=./obj_$VAR \
  ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' \
  GCC_ExtraCompilerFlags='-fPIC -finline-functions -fno-tree-vectorize ${EXTRA:-}' BASE_CXXFLAGS='${STD:--std=gnu++11}' ${targets[*]} 2>&1" \
  | grep -vE '^(echo|mkdir|g\+\+-4\.8|---- )' | grep -E 'error|Error|warning: (control|no return)|\*\*\*' || true
