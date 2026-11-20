#!/bin/bash
# Match engine/obj_<var> (client engine_linux32.mak build) against retail engine.so through the
# symbol lane's name map, with the name-independent search ("found").
# usage: client_match.sh <var> [base_var]   -> $RES/client_<var>.json
HERE=$(cd "$(dirname "$0")" && pwd)
L=${SRC:-$(cd "$HERE/../../../.." && pwd)}
RES=${RES:-/Volumes/Storage/sco/bms-survey/engine-r3-scratch/res}
PY=${PY:-$L/devtools/bytematch/.venv-bms/bin/python}
RETAIL=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/engine.so
MAP=${MAP:-/Volumes/Storage/sco/bms-survey/symbols/out/26713286/engine.lnx.map.r3f}
V=$1; B=$2
mkdir -p "$RES"
"$PY" "$L/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet ${NOSEARCH:+--no-search} \
  --retail-map "$MAP" --json "$RES/client_$V.json" "$RETAIL" "$L/engine/obj_$V"
"$PY" "$HERE/client_cov.py" "$RES/client_$V.json"
if [ -n "$B" ]; then
  "$PY" "$HERE/tu_report.py" "$RES/client_$V.json" --base "$RES/client_$B.json" ${TOP:+--top $TOP}
else
  "$PY" "$HERE/tu_report.py" "$RES/client_$V.json" ${TOP:+--top $TOP}
fi
