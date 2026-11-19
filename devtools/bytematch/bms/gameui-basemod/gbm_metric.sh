#!/bin/bash
# GameUI metric for this lane: found/named-exact of gameui/obj_<var> (ui/match_ui.sh), GameUI coverage
# including the vgui_controls and matsys_controls objects linked into GameUI (taken read-only from
# bms-ui-r2's last build, REF), and per-TU coverage of the BaseModUI range (gbm_range.py).
# usage: gbm_metric.sh <var>
HERE=$(cd "$(dirname "$0")" && pwd)
L=$(cd "$HERE/../../../.." && pwd)
V=$1
PY=$L/devtools/bytematch/.venv-bms/bin/python
UI=$L/devtools/bytematch/bms/ui
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/GameUI.so
MAP=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/GameUI.lnx.map
REF=${REF:-/Users/yashsingh/.t3/worktrees/source-engine/t3-345239ee-da4a4081615b0e6d}
RES=$L/obj_logs/res
mkdir -p "$RES"
"$UI/match_ui.sh" "$V" GameUI | tail -3
for n in "controls:vgui2/vgui_controls" "matsys_controls:vgui2/matsys_controls"; do
  out=$RES/ref_${n%%:*}_in_GameUI.json
  [ -f "$out" ] || "$PY" "$UI/fnmatch_named.py" --quiet --retail-map "$MAP" --json "$out" "$R" "$REF/${n#*:}/obj_ui10" > /dev/null
done
printf 'GameUI own        '; "$PY" "$UI/coverage.py" GameUI "$RES/${V}_GameUI.json" | sed 's/^GameUI: //'
printf 'GameUI + controls '; "$PY" "$UI/coverage.py" GameUI "$RES/${V}_GameUI.json" "$RES/ref_controls_in_GameUI.json" "$RES/ref_matsys_controls_in_GameUI.json" | sed 's/^GameUI: //'
"$PY" "$HERE/gbm_range.py" "$RES/${V}_GameUI.json"
