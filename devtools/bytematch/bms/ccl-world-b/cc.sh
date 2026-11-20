#!/bin/bash
# Compile lane TUs with the client project's command line (bms-client-r2 r6 build, PCH=0 style:
# cbase.h force-included) in a throwaway scout container (docker run --rm, 2 CPUs).
# usage: cc.sh <path.cpp> [...]     (paths relative to the tree root, e.g. game/client/c_triggers.cpp)
# Objects: $OBJ (default game/client/obj_cclb)/<basename>.o. Container name: $CTR (default
# bms-ccl-world-b-cc-<pid>), with this checkout mounted at /workspace/src.
# Env: XFLAGS (appended to the command line), JOBS (parallel compiles, default 2), ERRLINES,
# FASTAS (default 1: amd64 image's cc1plus + i386 image's as via COMPILER_PATH=/i386as; 0 for pure i386 image).
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
CTR=${CTR:-bms-ccl-world-b-cc-$$}
OBJ=${OBJ:-game/client/obj_cclb}
MOUNTS=()
if [ "${FASTAS:-1}" = 1 ] && [ -z "${IMAGE:-}" ]; then
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  MOUNTS=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
FLAGS=$(cat "$HERE/client_cflags.txt")
mkdir -p "$TREE/$OBJ"
dir=$(mktemp -d "$TREE/$OBJ/.cc.XXXX")
for f in "$@"; do
  b=$(basename "${f%.*}")
  cat > "$dir/$b.sh" <<EOF
cd /workspace/src/game/client
rm -f /workspace/src/$OBJ/$b.o
$FLAGS ${XFLAGS:-} -include cbase.h -o /workspace/src/$OBJ/$b.o -c /workspace/src/$f 2>&1 | grep -E 'error' | head -${ERRLINES:-15} | sed 's#^#$b: #'
EOF
done
docker run --rm --name "$CTR" --cpus 2 --platform linux/amd64 -v "$TREE":/workspace/src ${MOUNTS[@]+"${MOUNTS[@]}"} "$IMAGE" \
  bash -c "ls /workspace/src/${dir#$TREE/}/*.sh | xargs -P ${JOBS:-2} -n1 bash"
rm -rf "$dir"
