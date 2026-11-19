#!/bin/bash
# CLIENT_DLL syntax check of shared TUs (game/shared/bms files must keep compiling on the client).
# usage: ccl.sh game/shared/bms/foo.cpp [...]     runs ccl1.sh in this lane's container (cc.sh starts it)
for f in "$@"; do
  docker exec -e LINES_MAX="${LINES_MAX:-15}" "${NAME:-bms-cbw2-w2}" bash /workspace/src/devtools/bytematch/bms/cb-weapons2/ccl1.sh "$f"
done
