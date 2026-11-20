#!/bin/bash
# Compile client TUs with the client_linux32_bms.mak command line (recipe r3, gnu++11, cbase.h
# force-included like the precompiled header) in a throwaway scout container (docker run --rm,
# 2 CPUs) with this tree mounted at /workspace/src.
# usage: cc.sh game/client/bms/c_foo.cpp [...]     objects -> game/client/$OBJ/<base>.o
# Env: OBJ (default obj_ccl), EXTRA (more flags), JOBS (default 2), IMAGE
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
export OBJ=${OBJ:-obj_ccl}
mkdir -p "$TREE/game/client/$OBJ"
printf '%s\n' "$@" | docker run --rm -i --cpus 2 --name "bms-ccl-npcw-$$" --platform linux/amd64 \
  -v "$TREE":/workspace/src -e OBJ="$OBJ" -e EXTRA="${EXTRA:-}" "$IMAGE" \
  xargs -P "${JOBS:-2}" -n 1 bash /workspace/src/devtools/bytematch/bms/ccl-npc-weapons/cc1.sh
