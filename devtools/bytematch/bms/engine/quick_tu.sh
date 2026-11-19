#!/bin/bash
# engine-r3 copy of headers/quick_tu.sh (lane-prefixed container; engine_srv defaults to the i386 image, the client
# engine to the amd64 image, whose `as` keeps retail engine.so's long jumps). Compile a few TUs of one project in the scout image with build_in_image.sh's flags, for quick
# header experiments (no link, no report).
# usage: quick_tu.sh <tree> <variant> <projdir> <makefile> <objsuffix> <tu> ...
#   quick_tu.sh $X hdrx game/server server_linux32_srv_bms.mak _srv_server_bms baseentity player
# Objects land in <tree>/<projdir>/obj_<variant><objsuffix>/; the compile log on stdout.
set -euo pipefail
SRC=$(cd "$1" && pwd); VAR=$2; PROJ=$3; MAK=$4; SUF=$5; shift 5
case "$MAK" in *_srv*) IMG=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0 ;; *) IMG=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 ;; esac
IMAGE=${IMAGE:-$IMG}
ARCH=${ARCH:--m32 -march=i686 -msse -mfpmath=sse}
EXTRA=${EXTRA:--fPIC -finline-functions -fno-tree-vectorize}
OWN=${OWN:-}
objdir=./obj_${VAR}${SUF}
targets=$(for t in "$@"; do printf '%s/%s.o ' "$objdir" "$t"; done)
docker run --rm --cpus "${CPUS:-2}" --name "engine-r3-${VAR}-$$" --platform linux/amd64 -v "$SRC":/workspace/src \
  -v "$SRC/devtools/bytematch/bms/linux/image_env.sh":/image_env.sh:ro "$IMAGE" bash -c "
  . /image_env.sh; cd /workspace/src/$PROJ && make -f $MAK -k -j${JOBS:-3} CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
    CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=$objdir ARCH_FLAGS='$ARCH' \
    BASE_CXXFLAGS=-std=${STD:-gnu++11} GCC_ExtraCompilerFlags='${OWN:+$OWN }$EXTRA' $targets 2>&1 | grep -E 'error:|\*\*\*' | head -40"
