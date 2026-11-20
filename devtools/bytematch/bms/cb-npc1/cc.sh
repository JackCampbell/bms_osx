#!/bin/bash
# Compile server TUs with the server_linux32_bms.mak command line (recipe r3) in a one-shot
# scout container (--rm --cpus 2) that has this tree mounted at /workspace/src.
# usage: cc.sh game/server/bms/npc_foo.cpp [...]     objects -> game/server/obj_npc1/<base>.o
# Env: OBJ (default obj_npc1), EXTRA (more flags), JOBS (default 2), CPUS (default 2),
#      FASTAS (default 1: amd64 gcc + i386 as via COMPILER_PATH; 0 = i386 scout image).
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
export OBJ=${OBJ:-obj_npc1}
FASTAS=${FASTAS:-1}
CPUS=${CPUS:-2}
JOBS=${JOBS:-2}
FASTMOUNTS=()
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  FASTMOUNTS=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
fi
mkdir -p "$TREE/game/server/$OBJ"
printf '%s\n' "$@" | docker run -i --rm --cpus "$CPUS" --name "bms-cb-npc1-r2-$$" --platform linux/amd64 \
  -v "$TREE":/workspace/src "${FASTMOUNTS[@]}" \
  -e OBJ="$OBJ" -e EXTRA="${EXTRA:-}" "$IMAGE" \
  xargs -P "$JOBS" -n 1 bash /workspace/src/devtools/bytematch/bms/cb-npc1/cc1.sh
