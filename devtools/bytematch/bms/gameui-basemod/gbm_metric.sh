#!/bin/bash
# GameUI metric for this lane: strict found/named-exact of gameui/obj_<var> (gbm_fnmatch.py using
# linux/fnmatch_named.py's strict_exact()), GameUI coverage including the vgui_controls and
# matsys_controls objects linked into GameUI (taken read-only from bms-ui-r2's last build, REF), and
# per-TU coverage of the BaseModUI range (gbm_range.py).
# usage: [MAPVER=r3g|r3f|r3e|r3d|r3c|r3b|r3|r2] [FNFLAGS=--no-strict] gbm_metric.sh <var>
HERE=$(cd "$(dirname "$0")" && pwd)
L=$(cd "$HERE/../../../.." && pwd)
V=$1
PY=$L/devtools/bytematch/.venv-bms/bin/python
UI=$L/devtools/bytematch/bms/ui
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/GameUI.so
OUT=/Volumes/Storage/sco/bms-survey/symbols/out/26713286
MAPVER=${MAPVER:-r3g}
if [ "$MAPVER" = r2 ]; then
  export MAPS=$OUT
else
  export MAPS=/Volumes/Storage/sco/bms-survey/gameui-basemod-scratch/maps-$MAPVER
  mkdir -p "$MAPS" && ln -sf "$OUT/GameUI.lnx.map.$MAPVER" "$MAPS/GameUI.lnx.map"
  # coverage only needs the list of every retail function (names unused); r3* has no .csv
  ln -sf "$OUT/GameUI.lnx.csv" "$MAPS/GameUI.lnx.csv"
fi
MAP=$MAPS/GameUI.lnx.map
REF=${REF:-/Users/yashsingh/.t3/worktrees/source-engine/t3-345239ee-da4a4081615b0e6d}
RES=$L/obj_logs/res
mkdir -p "$RES"
FNFLAGS=${FNFLAGS:-}
TAG=${MAPVER}${FNFLAGS:+_nostrict}
"$PY" "$HERE/gbm_fnmatch.py" --quiet $FNFLAGS --retail-map "$MAP" --min-conf 0 --json "$RES/${V}_GameUI.json" "$R" "$L/gameui/obj_$V" > "$RES/${V}_GameUI.out" &
"$PY" "$HERE/gbm_fnmatch.py" --quiet $FNFLAGS --retail-map "$MAP" --min-conf 0.9 --json "$RES/${V}_GameUI_hi.json" "$R" "$L/gameui/obj_$V" > /dev/null &
wait
cat "$RES/${V}_GameUI.out"
"$PY" "$UI/summarize.py" "$RES/${V}_GameUI.json" "$RES/${V}_GameUI_hi.json" | tail -2
for n in "controls:vgui2/vgui_controls" "matsys_controls:vgui2/matsys_controls"; do
  out=$RES/ref_${n%%:*}_in_GameUI_$TAG.json
  refdir=$(ls -td "$REF/${n#*:}"/obj_ui* 2>/dev/null | head -1)
  [ -f "$out" ] || [ -z "$refdir" ] || "$PY" "$HERE/gbm_fnmatch.py" --quiet $FNFLAGS --retail-map "$MAP" --json "$out" "$R" "$refdir" > /dev/null
done
printf 'GameUI own        '; "$PY" "$UI/coverage.py" GameUI "$RES/${V}_GameUI.json" | sed 's/^GameUI: //'
printf 'GameUI + controls '; "$PY" "$UI/coverage.py" GameUI "$RES/${V}_GameUI.json" "$RES/ref_controls_in_GameUI_$TAG.json" "$RES/ref_matsys_controls_in_GameUI_$TAG.json" | sed 's/^GameUI: //'
"$PY" "$HERE/gbm_range.py" "$RES/${V}_GameUI.json"
