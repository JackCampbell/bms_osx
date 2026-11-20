#!/bin/bash
# Compile lane TUs with the client project's command line (client_cflags.txt, from the client lane's
# r6 build log; cbase.h force-included instead of the PCH copy) in a one-shot scout container.
# usage: cc.sh <path.cpp> [...]     (paths relative to the tree root, e.g. game/client/bms/c_env_pinch.cpp)
# Objects: $OBJ (default game/client/obj_ccl)/<basename>.o. Container: docker run --rm named $CTR-<pid>
# (default prefix bms-ccl-world-a-r2) with this checkout mounted at /workspace/src.
# Env: XFLAGS (appended to the command line), JOBS (parallel compiles, default 2), ERRLINES,
# IMAGE (default the i386 scout image, COMMON.md 07:23), FASTAS=1 (amd64 cc1plus + i386 as 2.22, same
# objects, build_tree.sh f14808c1; I386AS overrides the as directory).
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
CTR=${CTR:-bms-ccl-world-a-r2}
OBJ=${OBJ:-game/client/obj_ccl}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
FA=()
if [ "${FASTAS:-0}" = 1 ]; then
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  FA=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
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
docker run --rm --cpus 2 --name "$CTR-$$" --platform linux/amd64 ${FA[@]+"${FA[@]}"} -v "$TREE":/workspace/src "$IMAGE" \
  bash -c "ls /workspace/src/${dir#$TREE/}/*.sh | xargs -P ${JOBS:-2} -n1 bash"
rm -rf "$dir"
