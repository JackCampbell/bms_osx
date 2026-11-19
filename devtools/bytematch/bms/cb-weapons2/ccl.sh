#!/bin/bash
# CLIENT_DLL syntax check of shared TUs (game/shared/bms files must keep compiling on the client).
# usage: ccl.sh game/shared/bms/foo.cpp [...]     runs ccl1.sh in a one-shot container (2 CPUs)
TREE=$(cd "$(dirname "$0")/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
docker run --rm --name "bms-cbw2-ccl-$$" --cpus 2 --platform linux/amd64 -e LINES_MAX="${LINES_MAX:-15}" \
  -v "$TREE":/workspace/src -w /workspace/src/game/server "$IMAGE" \
  bash -c 'for f in "$@"; do bash /workspace/src/devtools/bytematch/bms/cb-weapons2/ccl1.sh "$f"; done' _ "$@"
