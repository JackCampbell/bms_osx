#!/bin/bash
# Compile client TUs with the client_linux32_bms.mak command line (recipe r3, -std=gnu++11,
# cbase.h force-included like the VPC precompiled header).
# usage: cc.sh game/client/bms/foo.cpp [...]     objects -> game/client/$OBJ/<base>.o
# Env:
#   OBJ    (default obj_hud)
#   EXTRA  (extra compiler flags)
#   JOBS   (default 2)
#   FASTAS (default 1: amd64 scout gcc + i386 as 2.22 via /i386as, identical objects, --rm --cpus 2)
#   CTR    (optional running container when FASTAS=0, default bms-ccl-hud)
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
export OBJ=${OBJ:-obj_hud}
JOBS=${JOBS:-2}
FASTAS=${FASTAS:-1}
mkdir -p "$TREE/game/client/$OBJ"
if [ "$FASTAS" = "1" ]; then
  exec docker run --rm --cpus 2 --name "bms-ccl-hud-cc-$$" \
    --platform linux/amd64 \
    -v "$TREE":/workspace/src \
    -v /Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as:/i386as:ro \
    -e COMPILER_PATH=/i386as \
    -e OBJ="$OBJ" -e EXTRA="${EXTRA:-}" -e JOBS="$JOBS" \
    registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 \
    bash -c 'printf "%s\n" "$@" | xargs -P "$JOBS" -n 1 bash /workspace/src/devtools/bytematch/bms/ccl-hud/cc1.sh' _ "$@"
else
  CTR=${CTR:-bms-ccl-hud}
  printf '%s\n' "$@" | xargs -P "$JOBS" -n 1 docker exec -e OBJ="$OBJ" -e EXTRA="${EXTRA:-}" "$CTR" \
    bash /workspace/src/devtools/bytematch/bms/ccl-hud/cc1.sh
fi
