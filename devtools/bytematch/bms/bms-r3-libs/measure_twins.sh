#!/bin/bash
# Use the existing strict matcher with the base symbol maps and their twin aliases.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
BASE=/Volumes/Expansion/mac-ports/blackmesa-work
PY=${PY:-"$BASE/int9/venv/bin/python"}
RETAIL=${RETAIL:-/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin}
MAPS=${MAPS:-/Volumes/Storage/sco/bms-survey/symbols/out/26713286}
OBJS=${OBJS:-"$BASE/bms-r3-libs/objs"}
RES=${1:?usage: measure_twins.sh result-dir [module ...]}
shift
if [ "$#" -eq 0 ]; then
  set -- datacache vphysics materialsystem studiorender
fi

mkdir -p "$RES"
for module in "$@"; do
  base_map="$MAPS/$module.lnx.map"
  objdir="$OBJS/${module}_obj_int3-i3"
  aliases="$RES/$module.aliases.map"
  "$PY" "$HERE/twin_aliases.py" "$RETAIL/${module}_srv.so" "$base_map" > "$aliases"
  "$PY" "$HERE/../linux/fnmatch_named.py" --quiet --no-search --json "$RES/$module.json" \
    --retail-map "$base_map" --retail-map "$aliases" --linked "$objdir/$module.so" \
    "$RETAIL/$module.so" "$objdir"
done
