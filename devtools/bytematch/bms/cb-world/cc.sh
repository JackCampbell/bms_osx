#!/bin/bash
# Compile lane TUs with the server project's recipe-r3 command line in a one-shot scout container.
# usage: cc.sh <path.cpp> [...]     (paths relative to the tree root, e.g. game/server/bms/env_laser.cpp)
# Objects: $OBJ (default game/server/obj_cbw)/<basename>.o. Container: $CTR (default bms-cb-world),
# run with --rm and --cpus $CPUS (default 2; don't raise it) with this checkout mounted at /workspace/src.
# Env: XFLAGS (appended to the command line), JOBS (parallel compiles, default 2), ERRLINES,
# IMAGE (default the i386 scout image, COMMON 07:23).
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
CTR=${CTR:-bms-cb-world}
OBJ=${OBJ:-game/server/obj_cbw}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
FLAGS=$(cat "$HERE/server_cflags.txt")
mkdir -p "$TREE/$OBJ"
dir=$(mktemp -d "$TREE/$OBJ/.cc.XXXX")
for f in "$@"; do
  b=$(basename "${f%.*}")
  cat > "$dir/$b.sh" <<EOF
cd /workspace/src/game/server
rm -f /workspace/src/$OBJ/$b.o
$FLAGS ${XFLAGS:-} -o /workspace/src/$OBJ/$b.o -c /workspace/src/$f 2>&1 | grep -E 'error' | head -${ERRLINES:-15} | sed 's#^#$b: #'
EOF
done
docker run --rm --name "$CTR-$$" --cpus "${CPUS:-2}" --platform linux/amd64 -v "$TREE":/workspace/src "$IMAGE" \
  bash -c "ls /workspace/src/${dir#$TREE/}/*.sh | xargs -P ${JOBS:-2} -n1 bash"
rm -rf "$dir"
