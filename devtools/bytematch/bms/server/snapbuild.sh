#!/bin/bash
# Build the server objects from an APFS clone of the tree so edits can continue during the build.
# usage: snapbuild.sh <variant> [makefile]   (default makefile: server_linux32_hl2mp.mak)
# Objects end up in game/server/obj_<variant>/ of this checkout, the log in obj_logs/.
# Env: SNAPROOT (default ~/.cache/bms-server-snap), JOBS (default 6), plus build_batch.sh's.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
VAR=$1; MAK=${2:-server_linux32_hl2mp.mak}
SNAP=${SNAPROOT:-$HOME/.cache/bms-server-snap}/$VAR
rm -rf "$SNAP"; mkdir -p "$SNAP/utils"
cd "$TREE"
for d in common public game devtools thirdparty; do cp -cR "$d" "$SNAP/"; done
cp -cR utils/common utils/lzma "$SNAP/utils/"
find "$SNAP/game" -maxdepth 3 -type d -name 'obj_*' -prune -exec rm -rf {} +
JOBS=${JOBS:-6} SRC="$SNAP" LOGS="$TREE/obj_logs" "$TREE/devtools/bytematch/bms/linux/build_batch.sh" "$VAR" "game/server:$MAK"
rm -rf "$TREE/game/server/obj_$VAR"
mv "$SNAP/game/server/obj_$VAR" "$TREE/game/server/obj_$VAR"
rm -rf "$SNAP"
