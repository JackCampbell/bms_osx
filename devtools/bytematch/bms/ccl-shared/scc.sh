#!/bin/bash
# Compile server TUs with game/server/server_linux32_bms.mak (recipe r3, the cb-weapons cc.sh flags)
# in a throwaway scout container, to check that shared files still build for the server.
# usage: scc.sh game/shared/bms/foo.cpp [...]      objects -> game/server/$OBJ/<base>.o
# Env: OBJ (default obj_ccls_srv), CPUS (default 2), IMAGE,
#      SRC (compile this file instead, with the flags of the one named; object keeps the named basename)
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
OBJ=${OBJ:-obj_ccls_srv}
mkdir -p "$TREE/game/server/$OBJ"
for f in "$@"; do
  b=$(basename "$f" .cpp)
  docker run --rm --cpus "${CPUS:-2}" --platform linux/amd64 --name "bms-ccls-srv-$b-$$" \
    -v "$TREE":/workspace/src -v "$TREE/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro \
    -w /workspace/src/game/server "$IMAGE" bash -c "
      printf 'include \$(MAKEFILE_ARG)\nobjs: \$(OBJS)\n' > /tmp/objs.mak
      cmd=\$(make -f /tmp/objs.mak MAKEFILE_ARG=server_linux32_bms.mak -B -n CFG=release \
        VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=./$OBJ \
        ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' GCC_ExtraCompilerFlags='-fPIC -finline-functions -fno-tree-vectorize' \
        BASE_CXXFLAGS='-std=gnu++11' ./$OBJ/$b.o | grep -o 'g++-4.8 .*' | sed -e 's| -MMD.*-MT [^ ]*||')
      [ -n \"$SRC\" ] && cmd=\$(echo \"\$cmd\" | sed -e 's| -c [^ ]*| -c /workspace/src/$SRC|')
      rm -f ./$OBJ/$b.o
      eval \$cmd 2> ./$OBJ/$b.err
      if [ -s ./$OBJ/$b.o ]; then rm -f ./$OBJ/$b.err; else echo FAILED $f; grep -m 15 error ./$OBJ/$b.err; fi"
done
