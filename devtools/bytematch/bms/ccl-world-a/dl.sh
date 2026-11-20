#!/bin/bash
# Diff compiled functions against retail: dl.sh <link> <sym-regex> <0xaddr> [<sym-regex> <0xaddr> ...]
# Env: ALL=1 prints the full side-by-side listing (default: only differing lines with their line number).
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
PY=$TREE/devtools/bytematch/.venv-bms/bin/python
link=$1; shift
obj=$TREE/game/client/obj_ccl/$(basename "$(awk -v l="$link" '$1 == l {print $2}' "$HERE/paths.txt")" .cpp).o
while [ $# -ge 2 ]; do
  if [ -n "$ALL" ]; then "$PY" "$HERE/lane.py" diff "$obj" "$1" "$2" --lines 100000
  else "$PY" "$HERE/lane.py" diff "$obj" "$1" "$2" --lines 100000 | awk '/^==|^--/ {print; next} {n++} /^\*/ {print n": "$0}'
  fi
  shift 2
done
