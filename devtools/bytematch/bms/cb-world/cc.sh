#!/bin/bash
# Compile lane TUs with the server project's recipe-r3 command line in a one-shot scout container.
# usage: cc.sh <path.cpp> [...]     (paths relative to the tree root, e.g. game/server/bms/env_laser.cpp)
# Objects: $OBJ (default game/server/obj_cbw)/<basename>.o. Container: $CTR (default bms-cb-world),
# run with --rm and --cpus $CPUS (default 2; don't raise it) with this checkout mounted at /workspace/src.
# Env: XFLAGS (appended to the command line), JOBS (parallel compiles, default 2), ERRLINES,
# IMAGE (default the i386 scout image, COMMON 07:23), PCH=1 (precompile game/server/cbase.h once per
# command line into obj_logs/cbw-pch/<hash>/ and put it first on the quoted-include path; TUs whose first
# include isn't cbase.h compile as before. Same objects as without it). FASTAS=1: amd64 image's cc1plus plus the
# i386 image's as from $I386AS (COMMON 18:35; same code and data, 3-4x faster).
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
CTR=${CTR:-bms-cb-world}
OBJ=${OBJ:-game/server/obj_cbw}
MOUNTS=()
if [ "${FASTAS:-0}" = 1 ]; then
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  MOUNTS=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
FLAGS="$(cat "$HERE/server_cflags.txt") ${XFLAGS:-}"
mkdir -p "$TREE/$OBJ"
dir=$(mktemp -d "$TREE/$OBJ/.cc.XXXX")
PRE=
PQ=
if [ "${PCH:-0}" = 1 ]; then
  key=$(printf '%s %s' "$FLAGS" "$IMAGE" | md5 -q | cut -c1-10)
  pd=obj_logs/cbw-pch/$key
  mkdir -p "$TREE/$pd"
  PRE="[ -s /workspace/src/$pd/cbase.h.gch ] || { cd /workspace/src/game/server && $FLAGS -x c++-header /workspace/src/game/server/cbase.h -o /workspace/src/$pd/cbase.h.tmp > /workspace/src/$pd/err.txt 2>&1 && mv /workspace/src/$pd/cbase.h.tmp /workspace/src/$pd/cbase.h.gch; }"
  PQ="-iquote /workspace/src/$pd"
fi
for f in "$@"; do
  b=$(basename "${f%.*}")
  cat > "$dir/$b.sh" <<EOF
cd /workspace/src/game/server
rm -f /workspace/src/$OBJ/$b.o
$FLAGS $PQ -o /workspace/src/$OBJ/$b.o -c /workspace/src/$f 2>&1 | grep -E 'error' | head -${ERRLINES:-15} | sed 's#^#$b: #'
EOF
done
docker run --rm --name "$CTR-$$" --cpus "${CPUS:-2}" --platform linux/amd64 -v "$TREE":/workspace/src ${MOUNTS[@]+"${MOUNTS[@]}"} "$IMAGE" \
  bash -c "$PRE
ls /workspace/src/${dir#$TREE/}/*.sh | xargs -P ${JOBS:-2} -n1 bash"
rm -rf "$dir"
