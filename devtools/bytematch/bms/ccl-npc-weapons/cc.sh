#!/bin/bash
# Compile client TUs with the client_linux32_bms.mak command line (recipe r3, gnu++11, cbase.h
# force-included like the precompiled header) in a running scout container that has this tree
# mounted at /workspace/src.
# usage: cc.sh game/client/bms/c_foo.cpp [...]     objects -> game/client/$OBJ/<base>.o
# Env: CTR (container, default bms-ccl-npcw), OBJ (default obj_ccl), EXTRA (more flags), JOBS (default 3)
# Start the container once:
#   docker run -d --name bms-ccl-npcw --platform linux/amd64 -v "$PWD":/workspace/src \
#     registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 sleep infinity
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
CTR=${CTR:-bms-ccl-npcw}
export OBJ=${OBJ:-obj_ccl}
mkdir -p "$TREE/game/client/$OBJ"
printf '%s\n' "$@" | xargs -P "${JOBS:-3}" -n 1 docker exec -e OBJ="$OBJ" -e EXTRA="${EXTRA:-}" "$CTR" \
  bash /workspace/src/devtools/bytematch/bms/ccl-npc-weapons/cc1.sh
