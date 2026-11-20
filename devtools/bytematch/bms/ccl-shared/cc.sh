#!/bin/bash
# Compile client TUs with the client_linux32_bms.mak command line (recipe r3, gnu++11, cbase.h
# force-included like the precompiled header).
# usage: cc.sh game/client/bms/c_foo.cpp [...]     objects -> game/client/$OBJ/<base>.o
# Env: OBJ (default obj_ccls), EXTRA (more flags), JOBS (default 1), CPUS (default 2), FASTAS=1,
#      CTR (exec in this running container instead of a throwaway `docker run --rm` per TU)
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
export OBJ=${OBJ:-obj_ccls} EXTRA=${EXTRA:-}
FA=()
if [ "${FASTAS:-0}" = 1 ]; then   # amd64 cc1plus + i386 as 2.22 (build_tree.sh f14808c1): same code, ~4x faster
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  FA=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
export FAS="${FA[*]}"
mkdir -p "$TREE/game/client/$OBJ"
if [ -n "$CTR" ]; then
  printf '%s\n' "$@" | xargs -P "${JOBS:-1}" -n 1 docker exec -e OBJ="$OBJ" -e EXTRA="${EXTRA:-}" "$CTR" \
    bash /workspace/src/devtools/bytematch/bms/ccl-shared/cc1.sh
else
  printf '%s\n' "$@" | xargs -P "${JOBS:-1}" -I{} sh -c \
    'docker run --rm --cpus "$1" --platform linux/amd64 --name "bms-ccls-$(basename "$2" .cpp)-$$" \
       -e OBJ="$OBJ" -e EXTRA="$EXTRA" $FAS -v "$3":/workspace/src "$4" \
       bash /workspace/src/devtools/bytematch/bms/ccl-shared/cc1.sh "$2"' \
    _ "${CPUS:-2}" {} "$TREE" "$IMAGE"
fi
