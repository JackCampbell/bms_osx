#!/bin/bash
# Compile server TUs with the server_linux32_bms.mak command line (recipe r3) in a running
# scout container that has this tree mounted at /workspace/src.
# usage: cc.sh game/server/bms/npc_foo.cpp [...]     objects -> game/server/obj_npc1/<base>.o
# Env: CTR (container, default bms-cb-npc1), OBJ (default obj_npc1), EXTRA (more flags), JOBS (default 4)
# Start the container once:
#   docker run -d --name bms-cb-npc1 --platform linux/amd64 -v "$PWD":/workspace/src \
#     registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 sleep infinity
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
CTR=${CTR:-bms-cb-npc1}
export OBJ=${OBJ:-obj_npc1}
mkdir -p "$TREE/game/server/$OBJ"
printf '%s\n' "$@" | xargs -P "${JOBS:-4}" -n 1 docker exec -e OBJ="$OBJ" -e EXTRA="${EXTRA:-}" "$CTR" \
  bash /workspace/src/devtools/bytematch/bms/cb-npc1/cc1.sh
