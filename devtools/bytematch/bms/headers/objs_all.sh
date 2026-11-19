#!/bin/bash
# Compile every object of one VPC makefile (no link) in the scout image, with quick_tu.sh's flags,
# for whole-module header before/after runs.
# usage: objs_all.sh <tree> <variant> <projdir> <makefile> <objsuffix>
#   objs_all.sh $H/c hdc-b game/client client_linux32_bms.mak _client_bms
# Objects land in <tree>/<projdir>/obj_<variant><objsuffix>/; full log in <tree>/obj_logs/hdr-<variant>.log.
set -euo pipefail
SRC=$(cd "$1" && pwd); VAR=$2; PROJ=$3; MAK=$4; SUF=$5
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
ARCH=${ARCH:--m32 -march=i686 -msse -mfpmath=sse}
EXTRA=${EXTRA:--fPIC -finline-functions -fno-tree-vectorize}
OWN=${OWN:-}
objdir=./obj_${VAR}${SUF}
targets=$(grep -oE '^\$\(OBJ_DIR\)/[^ :]+\.o' "$SRC/$PROJ/$MAK" | sort -u | sed "s|^\$(OBJ_DIR)|$objdir|" | tr '\n' ' ')
mkdir -p "$SRC/obj_logs"
log="$SRC/obj_logs/hdr-$VAR.log"
echo "$(echo $targets | wc -w) objects, JOBS=${JOBS:-2}, log $log"
start=$(date +%s)
docker run --rm --cpus "${CPUS:-2}" --name "hdr-r2-${VAR}-$$" --platform linux/amd64 -v "$SRC":/workspace/src \
  -v "$SRC/devtools/bytematch/bms/linux/image_env.sh":/image_env.sh:ro "$IMAGE" bash -c "
  . /image_env.sh; cd /workspace/src/$PROJ && make -f $MAK -k -j${JOBS:-2} CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
    CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=$objdir ARCH_FLAGS='$ARCH' \
    BASE_CXXFLAGS=-std=${STD:-gnu++11} GCC_ExtraCompilerFlags='${OWN:+$OWN }$EXTRA' $targets" > "$log" 2>&1 || true
echo "objects: $(find "$SRC/$PROJ/$objdir" -name '*.o' | wc -l), errors: $(grep -c 'error:' "$log" || true), elapsed $(( $(date +%s) - start ))s"
