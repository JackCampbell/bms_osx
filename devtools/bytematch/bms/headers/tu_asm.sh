#!/bin/bash
# Compile TUs of another lane's worktree to assembly (read-only mount, nothing written there) and
# assemble them with the image's `as`, for jumprelax.py / brsize.py.
# usage: tu_asm.sh <worktree> <projdir> <makefile> <outdir> <basename> ...
#   tu_asm.sh ~/.t3/worktrees/source-engine/t3-... game/server server_linux32_bms.mak /tmp/x npc_gonarch
# Writes <outdir>/<basename>.s and .o. Env: IMAGE (default amd64 scout), CPUS (2).
set -euo pipefail
W=$(cd "$1" && pwd); PROJ=$2; MAK=$3; OUT=$(mkdir -p "$4" && cd "$4" && pwd); shift 4
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
cpuinfo=()
[ -f "$W/devtools/bytematch/bms/linux/fake_cpuinfo" ] && cpuinfo=(-v "$W/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro)
# MAKSRC=<file>: makefile to use when the worktree has none (mounted over <projdir>/<makefile>)
MAKARG=$MAK
if [ -n "${MAKSRC:-}" ]; then
  cpuinfo+=(-v "$(cd "$(dirname "$MAKSRC")" && pwd)/$(basename "$MAKSRC")":"/mak/$MAK":ro)
  MAKARG=/mak/$MAK
fi
docker run --rm --name "hdr-r2-tuasm-$$" --cpus "${CPUS:-2}" --platform linux/amd64 \
  -v "$W":/workspace/src:ro "${cpuinfo[@]}" -v "$OUT":/out -w "/workspace/src/$PROJ" "$IMAGE" bash -c "
  [ -f /workspace/src/devtools/bytematch/bms/linux/image_env.sh ] && . /workspace/src/devtools/bytematch/bms/linux/image_env.sh
  printf 'include \$(MAKEFILE_ARG)\nobjs: \$(OBJS)\n\$(CURDIR)/$MAK: ;\n' > /tmp/objs.mak
  for b in $*; do
    cmd=\$(make -f /tmp/objs.mak MAKEFILE_ARG=$MAKARG -B -n CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
      CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=./obj_x \
      ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' \
      GCC_ExtraCompilerFlags='-fPIC -finline-functions -fno-tree-vectorize' BASE_CXXFLAGS='-std=gnu++11' \
      ./obj_x/\$b.o | grep -o 'g++-4.8 .*' | sed -e \"s| -o [^ ]*| -S -o /out/\$b.s|\" -e 's| -MMD.*-MT [^ ]*||')
    eval \$cmd 2>&1 | grep -E 'error' | head -5
    as --32 -o /out/\$b.o /out/\$b.s
  done"
