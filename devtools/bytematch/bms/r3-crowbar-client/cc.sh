#!/bin/bash
# Compile named client or server TUs in a one-shot scout container.
# usage: cc.sh (client|server|server_srv) path-or-basename ...
# Objects land in this worktree's obj_r3cc / obj_r3cs / obj_r3css.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
mod=${1:?client, server, or server_srv}; shift
[ "$#" -gt 0 ]
FASTAS=${FASTAS:-1}
FA=()
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  FA=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
fi
case "$mod" in
  client) dir=game/client; mak=client_linux32_bms.mak; obj=obj_r3cc ;;
  server) dir=game/server; mak=server_linux32_bms.mak; obj=obj_r3cs ;;
  server_srv) dir=game/server; mak=server_linux32_srv_bms.mak; obj=obj_r3css ;;
  *) exit 2 ;;
esac
mkdir -p "$TREE/$dir/$obj"
targets=()
for f in "$@"; do b=$(basename "$f" .cpp); targets+=("./$obj/$b.o"); done
docker run --rm --cpus "${CPUS:-2}" --platform linux/amd64 --name "bms-r3-crowbar-client-$mod-$$" \
  "${FA[@]}" \
  -v "$TREE":/workspace/src \
  -v "$TREE/devtools/bytematch/bms/linux/image_env.sh":/image_env.sh:ro \
  -v "$TREE/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro \
  -w /workspace/src/$dir "$IMAGE" \
  bash -ec '
    . /image_env.sh
    printf "include \$(MAKEFILE_ARG)\nobjs: \$(OBJS)\n" > /tmp/objs.mak
    make -f /tmp/objs.mak MAKEFILE_ARG="$1" -B -k -j2 \
      CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 CC=gcc-4.8 CXX=g++-4.8 AR="ar crs" CCACHE= \
      STEAM_RUNTIME_PATH=/usr OBJ_DIR="./$2" \
      "ARCH_FLAGS=-m32 -march=i686 -msse -mfpmath=sse" \
      "GCC_ExtraCompilerFlags=-fPIC -finline-functions -fno-tree-vectorize" \
      BASE_CXXFLAGS=-std=gnu++11 "${@:3}"
  ' bash "$mak" "$obj" "${targets[@]}"
