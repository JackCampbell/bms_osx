#!/bin/bash
# CLIENT_DLL syntax check of shared TUs (game/shared/bms files must keep compiling on the client).
# Copy of bms-cb-weapons2's cb-weapons2/ccl.sh that runs in this lane's cc.sh container.
# usage: ccl.sh game/shared/bms/foo.cpp [...]     (start the container with cc.sh first)
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
NAME=${NAME:-bms-cbw-$(echo "$TREE" | md5 -q 2>/dev/null | cut -c1-8 || echo x)}
for f in "$@"; do
  docker exec -e LINES_MAX="${LINES_MAX:-15}" -e EXTRA="${EXTRA:-}" "$NAME" bash /workspace/src/devtools/bytematch/bms/cb-weapons/ccl1.sh "$f"
done
