#!/bin/bash
# Lane metric for bms-small-r2: every owned module against its named retail _srv module
# (fnmatch_named.py), plus the predecessors' retail-side reports for dedicated_srv and the
# stripped launcher.so / filesystem_stdio.so.
# usage: match.sh <var> [libs|ded|phys ...]     -> obj_logs/res/<var>_<module>.json
# Env: SRC (tree root), RES (default $SRC/obj_logs/res), PY (venv python).
HERE=$(cd "$(dirname "$0")" && pwd)
B=$HERE/..
V=$1; shift
L=${SRC:-$(cd "$HERE/../../../.." && pwd)}
export RES=${RES:-$L/obj_logs/res}
PY=${PY:-$HERE/../../.venv-bms/bin/python}
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
groups=("$@")
[ ${#groups[@]} -eq 0 ] && groups=(libs ded phys)
mkdir -p "$RES"
for g in "${groups[@]}"; do
  case $g in
    libs) "$B/libs/match.sh" "$V" ;;
    ded)
      "$B/dedicated/report_dedicated.sh" "$V" | tail -n +1 | grep -E "^objects|^ *component|^ *dedicated|^ *filesystem|^ *valve_crypto|^ *tier0" 
      "$PY" "$B/linux/summarize.py" "$RES/${V}_dedicated.json" | tail -1
      for m in dedicated_main; do
        [ -d "$L/$m/obj_$V" ] && echo "$m: $(ls "$L/$m/obj_$V"/*.o | wc -l) objects"
      done ;;
    client)
      for m in launcher filesystem_stdio; do
        echo "-- $m.so (strict + .r3c map)"
        "$B/dedicated/report_stripped.sh" $m "$V" | grep -E "^objects|^ *(component|launcher|filesystem|valve_crypto) "
      done
      for m in launcher_main; do
        [ -d "$L/$m/obj_$V" ] && echo "$m: $(ls "$L/$m/obj_$V"/*.o | wc -l) objects"
      done ;;
    phys)
      "$PY" "$B/linux/fnmatch_named.py" --quiet --no-search --json "$RES/${V}_vphysics.json" "$R/vphysics_srv.so" \
        "$L/vphysics/obj_$V" > /dev/null &
      "$PY" "$B/linux/fnmatch_named.py" --quiet --no-search --json "$RES/${V}_ivp.json" "$R/vphysics_srv.so" \
        "$L/ivp/ivp_physics/obj_$V" "$L/ivp/ivp_compact_builder/obj_$V" "$L/ivp/havana/obj_$V" \
        "$L/ivp/havana/havok/hk_base/obj_$V" "$L/ivp/havana/havok/hk_math/obj_$V" > /dev/null &
      wait
      "$PY" "$B/linux/summarize.py" "$RES/${V}_ivp.json" "$RES/${V}_vphysics.json" ;;
  esac
done
