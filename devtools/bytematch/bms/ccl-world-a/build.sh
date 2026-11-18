#!/bin/bash
# Compile every lane TU (paths.txt) or the given links, then print the lane metric.
# usage: build.sh [link ...]      Env: as cc.sh (OBJ, JOBS); METRIC_JSON writes the metric JSON.
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
OBJ=${OBJ:-game/client/obj_ccl}
if [ $# -gt 0 ]; then
  files=$(for l in "$@"; do awk -v l="$l" '$1 == l {print $2}' "$HERE/paths.txt"; done)
else
  files=$(awk '!/^#/ {print $2}' "$HERE/paths.txt")
fi
cd "$TREE"
OBJ=$OBJ "$HERE/cc.sh" $files
objs=$(for f in $(awk '!/^#/ {print $2}' "$HERE/paths.txt"); do b=$(basename "${f%.*}"); [ -f "$OBJ/$b.o" ] && echo "$OBJ/$b.o"; done)
"$TREE/devtools/bytematch/.venv-bms/bin/python" "$HERE/lane.py" metric --no-search ${METRIC_JSON:+--json $METRIC_JSON} $objs
