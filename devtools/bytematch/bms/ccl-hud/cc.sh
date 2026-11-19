#!/bin/bash
# Compile client TUs with the client_linux32_bms.mak command line (recipe r3, -std=gnu++11,
# cbase.h force-included like the VPC precompiled header) in a running scout container that has
# this tree mounted at /workspace/src.
# usage: cc.sh game/client/bms/foo.cpp [...]     objects -> game/client/obj_hud/<base>.o
# Env: CTR (container, default bms-ccl-hud), OBJ (default obj_hud), EXTRA (more flags), JOBS (default 3)
# Start the container once:
#   docker run -d --cpus 2 --name bms-ccl-hud --platform linux/amd64 -v "$PWD":/workspace/src \
#     registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0 sleep infinity
# (i386 image for every module, COMMON 07:23; its as 2.22 relaxes jumps like retail)
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
CTR=${CTR:-bms-ccl-hud}
export OBJ=${OBJ:-obj_hud}
mkdir -p "$TREE/game/client/$OBJ"
printf '%s\n' "$@" | xargs -P "${JOBS:-3}" -n 1 docker exec -e OBJ="$OBJ" -e EXTRA="${EXTRA:-}" "$CTR" \
  bash /workspace/src/devtools/bytematch/bms/ccl-hud/cc1.sh
