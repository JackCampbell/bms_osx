#!/bin/bash
# Match engine/obj_<var> against retail engine_srv.so and print the per-TU summary.
# usage: match.sh <var> [base_var]   -> $RES/engine_<var>.json (default RES: engine-scratch/res)
# With base_var, also prints per-TU deltas and regressions against engine_<base_var>.json.
HERE=$(cd "$(dirname "$0")" && pwd)
L=${SRC:-$(cd "$HERE/../../../.." && pwd)}
RES=${RES:-/Volumes/Storage/sco/bms-survey/engine-scratch/res}
PY=${PY:-$L/devtools/bytematch/.venv-bms/bin/python}
RETAIL=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/engine_srv.so
V=$1; B=$2
mkdir -p "$RES"
"$PY" "$L/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search --json "$RES/engine_$V.json" \
  "$RETAIL" "$L/engine/obj_$V"
if [ -n "$B" ]; then
  "$PY" "$HERE/tu_report.py" "$RES/engine_$V.json" --base "$RES/engine_$B.json" ${TOP:+--top $TOP}
else
  "$PY" "$HERE/tu_report.py" "$RES/engine_$V.json" ${TOP:+--top $TOP}
fi
