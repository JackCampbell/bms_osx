#!/bin/bash
# Strict-score Linux objects of a render module against Linux retail (render-r2's corrected map).
# usage: linux_score.sh <lib> <out.json> <obj>...   e.g. linux_score.sh shaderapidx9 /tmp/x.json obj_a/shaderapidx8.o
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
lib=$1; out=$2; shift 2
PY=${PY:-$SRC/devtools/bytematch/.venv-bms/bin/python}
[ -x "$PY" ] || PY=/Users/yashsingh/.t3/worktrees/source-engine/t3-9a8700d0-9dd11425985fa8c2/devtools/bytematch/.venv-bms/bin/python
MAP=${MAP:-/Users/yashsingh/.t3/worktrees/source-engine/t3-9a8700d0-9dd11425985fa8c2/obj_logs/maps/$lib.lnx.map.r3b}
[ -f "$MAP" ] || MAP=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/$lib.lnx.map.r3c
T=$(mktemp -d); for o in "$@"; do cp "$o" "$T/"; done
"$PY" "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search --retail-map "$MAP" --json "$out" \
  /Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/$lib.so "$T"/*.o | sed -n '1p;3p'
rm -rf "$T"
