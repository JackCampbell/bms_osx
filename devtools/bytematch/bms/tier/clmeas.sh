#!/bin/bash
# Match object dirs against a stripped retail module through the round-3 name maps, save
# res/<label>_<module>.json, print the summary and the rank.py list of unmatched retail bytes.
# usage: clmeas.sh <label> <module> <objdir>... [-- base label]
#   module: client, engine, GameUI, filesystem_stdio, ... (bms/bin or bin; .so added)
#   Env: MAP (default <module>.lnx.map.r3), CONF (min confidence, default 0), TOP (default 30)
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
L=$1; MOD=$2; shift 2
objs=(); B=
while [ $# -gt 0 ]; do
  if [ "$1" = -- ]; then B=$2; break; fi
  objs+=("$1"); shift
done
D=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
SO=$D/bms/bin/$MOD.so; [ -f "$SO" ] || SO=$D/bin/$MOD.so
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/${MAP:-$MOD.lnx.map.r3}
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
RES=$SRC/obj_logs/res; mkdir -p "$RES"
J=$RES/${L}_$MOD.json
"$PY" "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --retail-map "$M" \
  --min-confidence "${CONF:-0}" --json "$J" "$SO" "${objs[@]}" | grep -v '^  '
"$PY" "$HERE/rank.py" --top "${TOP:-30}" "$MOD=$SO:$J:map=$M"
if [ -n "$B" ] && [ -f "$RES/${B}_$MOD.json" ]; then
  echo "-- vs $B"; "$PY" "$HERE/regress.py" "$RES/${B}_$MOD.json" "$J" | tail -6
fi
