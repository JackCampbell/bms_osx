#!/bin/bash
# Compile lane TUs with the client project's command line (client_cflags.txt, from the client lane's
# r6 build log; cbase.h force-included instead of the PCH copy) in a persistent scout container.
# usage: cc.sh <path.cpp> [...]     (paths relative to the tree root, e.g. game/client/bms/c_env_pinch.cpp)
# Objects: $OBJ (default game/client/obj_ccl)/<basename>.o. Container: $CTR (default bms-ccl-world-a-r2),
# started on demand with this checkout mounted at /workspace/src.
# Env: XFLAGS (appended to the command line), JOBS (parallel compiles, default 3), ERRLINES.
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
CTR=${CTR:-bms-ccl-world-a-r2}
OBJ=${OBJ:-game/client/obj_ccl}
IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
if ! docker inspect -f '{{.State.Running}}' "$CTR" 2>/dev/null | grep -q true; then
  docker rm -f "$CTR" >/dev/null 2>&1
  docker run -d --cpus 2 --name "$CTR" --platform linux/amd64 -v "$TREE":/workspace/src "$IMAGE" sleep infinity >/dev/null
fi
FLAGS=$(cat "$HERE/client_cflags.txt")
mkdir -p "$TREE/$OBJ"
dir=$(mktemp -d "$TREE/$OBJ/.cc.XXXX")
for f in "$@"; do
  b=$(basename "${f%.*}")
  cat > "$dir/$b.sh" <<EOF
cd /workspace/src/game/client
rm -f /workspace/src/$OBJ/$b.o
$FLAGS ${XFLAGS:-} -o /workspace/src/$OBJ/$b.o -c /workspace/src/$f -include /workspace/src/game/client/cbase.h 2>&1 | grep -E 'error' | head -${ERRLINES:-15} | sed 's#^#$b: #'
EOF
done
docker exec "$CTR" bash -c "ls /workspace/src/${dir#$TREE/}/*.sh | xargs -P ${JOBS:-3} -n1 bash"
rm -rf "$dir"
