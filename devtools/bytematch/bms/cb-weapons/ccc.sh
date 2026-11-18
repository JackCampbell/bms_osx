#!/bin/bash
# Compile shared TUs/probes with the client.so flags (ccc1.sh, copied from bms-ccl-npc-weapons' cc1.sh)
# in cc.sh's container, to keep game/shared/bms headers client-safe.
# usage: ccc.sh <path relative to the tree> [...]     objects go to game/client/obj_cbwc/
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
NAME=${NAME:-bms-cbw-$(echo "$TREE" | md5 -q 2>/dev/null | cut -c1-8 || echo x)}
docker inspect -f '{{.State.Running}}' "$NAME" 2>/dev/null | grep -q true || "$HERE/cc.sh" >/dev/null 2>&1 || true
mkdir -p "$TREE/game/client/obj_cbwc"
for f in "$@"; do
  docker exec -e OBJ=/workspace/src/game/client/obj_cbwc "$NAME" bash /workspace/src/devtools/bytematch/bms/cb-weapons/ccc1.sh "$f"
done
