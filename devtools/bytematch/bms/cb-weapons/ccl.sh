#!/bin/bash
# CLIENT_DLL syntax check of shared TUs (game/shared/bms files must keep compiling on the client).
# Copy of bms-cb-weapons2's cb-weapons2/ccl.sh, in a one-shot container (--rm, --cpus 2).
# usage: ccl.sh game/shared/bms/foo.cpp [...]
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
cmds=""
for f in "$@"; do cmds+="bash /workspace/src/devtools/bytematch/bms/cb-weapons/ccl1.sh $f; "; done
docker run --rm --name "bms-cbw-ccl-$$" --cpus "${CPUS:-2}" --platform linux/amd64 -v "$TREE":/workspace/src \
  -e LINES_MAX="${LINES_MAX:-15}" -e EXTRA="${EXTRA:-}" -w /workspace/src/game/client "$IMAGE" bash -c "$cmds"
