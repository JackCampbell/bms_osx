#!/bin/bash
# Build a composite object dir (symlinks): a previous composite or full-build obj dir with some objects
# replaced by quick-compiled ones, then match it like client_match.sh / match.sh do.
# usage: composite.sh srv|cl <new_name> <base_dir> <quick_var> <obj> [<obj> ...]
#   composite.sh srv rF1 /tmp/engr3_rE1 e3s world     -> /tmp/engr3_rF1, $RES/engine_rF1.json
#   composite.sh cl  cF1 /tmp/engr3_cE1 e3q world cdll_engine_int   -> $RES/client_cF1.json
# FNM=<matcher> and MATCH_ARGS (e.g. --check-literals) override the matcher; MAP= the engine.so name map (default .r3b).
set -euo pipefail
L=$(cd "$(dirname "$0")/../../../.." && pwd)
M=$1; N=$2; B=$3; Q=$4; shift 4
RES=${RES:-/Volumes/Storage/sco/bms-survey/engine-r3-scratch/res}
D=/tmp/engr3_$N
rm -rf "$D"; mkdir -p "$D"
for f in "$B"/*.o; do ln -s "$(readlink "$f" || echo "$f")" "$D/$(basename "$f")"; done
for o in "$@"; do rm -f "$D/$o.o"; ln -s "$L/engine/obj_$Q/$o.o" "$D/$o.o"; done
PY=$L/devtools/bytematch/.venv-bms/bin/python
FNM=${FNM:-$L/devtools/bytematch/bms/linux/fnmatch_named.py}
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
if [ "$M" = srv ]; then
  "$PY" "$FNM" ${MATCH_ARGS:-} --quiet --no-search --json "$RES/engine_$N.json" "$R/engine_srv.so" "$D"
else
  "$PY" "$FNM" ${MATCH_ARGS:-} --quiet \
    --retail-map ${MAP:-/Volumes/Storage/sco/bms-survey/symbols/out/26713286/engine.lnx.map.r3b} \
    --json "$RES/client_$N.json" "$R/engine.so" "$D"
  "$PY" "$L/devtools/bytematch/bms/engine/client_cov.py" "$RES/client_$N.json"
fi
