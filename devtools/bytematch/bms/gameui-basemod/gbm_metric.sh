#!/bin/bash
# GameUI metric for this lane: found/named-exact of gameui/obj_<var> (ui/match_ui.sh), GameUI coverage
# including the vgui_controls and matsys_controls objects linked into GameUI (taken read-only from
# bms-ui-r2's last build, REF), and per-TU coverage of the BaseModUI range (gbm_range.py).
# usage: [MAPVER=r2] gbm_metric.sh <var>
# MAPVER=r3 (default) names GameUI.so with bms-symbols-r3's GameUI.lnx.map.r3 (through a symlink dir,
# since match_ui.sh takes <module>.lnx.map from $MAPS); MAPVER=r2 uses the round-2 map.
HERE=$(cd "$(dirname "$0")" && pwd)
L=$(cd "$HERE/../../../.." && pwd)
V=$1
PY=$L/devtools/bytematch/.venv-bms/bin/python
UI=$L/devtools/bytematch/bms/ui
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/GameUI.so
OUT=/Volumes/Storage/sco/bms-survey/symbols/out/26713286
MAPVER=${MAPVER:-r3}
if [ "$MAPVER" = r3 ]; then
  export MAPS=/Volumes/Storage/sco/bms-survey/gameui-basemod-scratch/maps-r3
  mkdir -p "$MAPS" && ln -sf "$OUT/GameUI.lnx.map.r3" "$MAPS/GameUI.lnx.map"
  # coverage only needs the list of every retail function (names unused); r3 has no .csv
  ln -sf "$OUT/GameUI.lnx.csv" "$MAPS/GameUI.lnx.csv"
else
  export MAPS=$OUT
fi
MAP=$MAPS/GameUI.lnx.map
REF=${REF:-/Users/yashsingh/.t3/worktrees/source-engine/t3-345239ee-da4a4081615b0e6d}
RES=$L/obj_logs/res
mkdir -p "$RES"
"$UI/match_ui.sh" "$V" GameUI | tail -3
for n in "controls:vgui2/vgui_controls" "matsys_controls:vgui2/matsys_controls"; do
  out=$RES/ref_${n%%:*}_in_GameUI_$MAPVER.json
  [ -f "$out" ] || "$PY" "$UI/fnmatch_named.py" --quiet --retail-map "$MAP" --json "$out" "$R" "$REF/${n#*:}/obj_ui10" > /dev/null
done
printf 'GameUI own        '; "$PY" "$UI/coverage.py" GameUI "$RES/${V}_GameUI.json" | sed 's/^GameUI: //'
printf 'GameUI + controls '; "$PY" "$UI/coverage.py" GameUI "$RES/${V}_GameUI.json" "$RES/ref_controls_in_GameUI_$MAPVER.json" "$RES/ref_matsys_controls_in_GameUI_$MAPVER.json" | sed 's/^GameUI: //'
"$PY" "$HERE/gbm_range.py" "$RES/${V}_GameUI.json"
