#!/bin/bash
# Match the lane's objects of variant <var> and save them as res/<label>_*.json, then
# summarize and list gained/lost functions against res/<base>_*.json when given.
# usage: meas.sh <var> <label> [base]     Env: ONLY (regex on result names), ENGINE=1,
#        T23V (variant of the tier2/tier3/appframework _srv objects, default <var>)
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
V=$1; L=$2; B=$3
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
FN="$PY $SRC/devtools/bytematch/bms/linux/fnmatch_named.py --quiet --no-search"
RES=$SRC/obj_logs/res
IFC=; [ -d "$SRC/interfaces/obj_${T23V:-$V}" ] && IFC="$SRC/interfaces/obj_${T23V:-$V}"
pairs=(
  "tier0|libtier0_srv.so|$SRC/tier0/obj_$V"
  "vstdlib|libvstdlib_srv.so|$SRC/vstdlib/obj_$V"
  "tier1_in_dedicated|dedicated_srv.so|$SRC/tier1/obj_$V $IFC"
  "tier1_in_engine|engine_srv.so|$SRC/tier1/obj_$V $IFC"
  "mathlib_in_engine|engine_srv.so|$SRC/mathlib/obj_$V"
)
W=${T23V:-$V}
pairs+=(
  "tier2_in_engine|engine_srv.so|$SRC/tier2/obj_$W"
  "tier3_in_engine|engine_srv.so|$SRC/tier3/obj_$W"
  "appframework_in_engine|engine_srv.so|$SRC/appframework/obj_$W"
  "tier2_in_dedicated|dedicated_srv.so|$SRC/tier2/obj_$W"
  "appframework_in_dedicated|dedicated_srv.so|$SRC/appframework/obj_$W"
)
[ -n "$ENGINE" ] && pairs+=("engine_srv|engine_srv.so|$SRC/engine/obj_$V")
names=()
for p in "${pairs[@]}"; do
  IFS='|' read -r name so objs <<< "$p"
  [ -n "$ONLY" ] && ! [[ $name =~ $ONLY ]] && continue
  [ -d "${objs%% *}" ] || continue
  $FN --json "$RES/${L}_$name.json" "$R/$so" $objs > /dev/null &
  names+=("$name")
done
wait
cd "$RES"
files=(); for n in "${names[@]}"; do [ -n "$B" ] && [ -f "${B}_$n.json" ] && files+=("${B}_$n.json"); files+=("${L}_$n.json"); done
"$PY" "$SRC/devtools/bytematch/bms/linux/summarize.py" "${files[@]}"
if [ -n "$B" ]; then
  for n in "${names[@]}"; do
    [ -f "${B}_$n.json" ] || continue
    echo "-- $n"; "$PY" "$HERE/regress.py" "${B}_$n.json" "${L}_$n.json" | tail -4
  done
fi
