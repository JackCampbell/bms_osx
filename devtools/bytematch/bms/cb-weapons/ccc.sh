#!/bin/bash
# Compile shared TUs/probes with the client.so flags (ccc1.sh, copied from bms-ccl-npc-weapons' cc1.sh)
# in a one-shot container (--rm, --cpus 2), to keep game/shared/bms headers client-safe.
# usage: ccc.sh <path relative to the tree> [...]     objects go to game/client/obj_cbwc/
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
FASTAS=${FASTAS:-1}
FA=()
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  FA=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
fi
mkdir -p "$TREE/game/client/obj_cbwc"
cmds=""
for f in "$@"; do cmds+="bash /workspace/src/devtools/bytematch/bms/cb-weapons/ccc1.sh $f; "; done
docker run --rm --name "bms-cbw-ccc-$$" --cpus "${CPUS:-2}" --platform linux/amd64 "${FA[@]}" -v "$TREE":/workspace/src \
  -e OBJ=/workspace/src/game/client/obj_cbwc -w /workspace/src/game/client "$IMAGE" bash -c "$cmds"
