#!/bin/bash
# Match the UI lane's objects of variant <var> against the stripped retail modules, with names
# from the symbol-port maps (all tiers, and the high tier >= 0.9 as *_hi).
# usage: match_ui.sh <var> [name ...]   -> $RES/<var>_<name>{,_hi}.json, then a summary table
# Env: SRC (tree root, default this checkout), RES (default $SRC/obj_logs/res),
#      PY (python with linux/requirements.txt), MAPS (symbols/out/<build>), SEARCH=0 (skip the
#      name-independent search; faster), MAPEXT (map suffix, default .r3c = bms-symbols-r3 corrected
#      round 3, falling back to .r3b/.r3 for modules without one; MAPEXT= for the round-2 maps),
#      FNFLAGS (extra fnmatch_named.py flags, e.g. --no-strict for the masked-bytes-only count).
HERE=$(cd "$(dirname "$0")" && pwd)
V=$1; shift
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
MAPS=${MAPS:-/Volumes/Storage/sco/bms-survey/symbols/out/26713286}
MAPEXT=${MAPEXT-.r3e}
L=${SRC:-$(cd "$HERE/../../../.." && pwd)}
RES=${RES:-$L/obj_logs/res}
PYBIN=${PY:-$HERE/../../.venv-bms/bin/python}
SEARCH_FLAG=; [ "${SEARCH:-1}" = 0 ] && SEARCH_FLAG=--no-search
mkdir -p "$RES"
cd "$RES"
# name|retail .so|map|object dirs
pairs=(
  "inputsystem|inputsystem.so|inputsystem|$L/inputsystem/obj_$V"
  "vgui2|vgui2.so|vgui2|$L/vgui2/src/obj_$V"
  "surfacelib_in_vgui2|vgui2.so|vgui2|$L/vgui2/vgui_surfacelib/obj_$V"
  "vguimatsurface|vguimatsurface.so|vguimatsurface|$L/vguimatsurface/obj_$V"
  "surfacelib_in_vguimatsurface|vguimatsurface.so|vguimatsurface|$L/vgui2/vgui_surfacelib/obj_$V"
  "controls_in_vguimatsurface|vguimatsurface.so|vguimatsurface|$L/vgui2/vgui_controls/obj_$V"
  "GameUI|GameUI.so|GameUI|$L/gameui/obj_$V"
  "controls_in_GameUI|GameUI.so|GameUI|$L/vgui2/vgui_controls/obj_$V"
  "matsys_controls_in_GameUI|GameUI.so|GameUI|$L/vgui2/matsys_controls/obj_$V"
  "ServerBrowser|ServerBrowser.so|ServerBrowser|$L/serverbrowser/obj_$V"
  "controls_in_ServerBrowser|ServerBrowser.so|ServerBrowser|$L/vgui2/vgui_controls/obj_$V"
  "GameUI2|GameUI2.so|GameUI2|$L/gameui2/obj_$V"
  "controls_in_GameUI2|GameUI2.so|GameUI2|$L/vgui2/vgui_controls/obj_$V"
  "matsys_controls_in_GameUI2|GameUI2.so|GameUI2|$L/vgui2/matsys_controls/obj_$V"
  "BlackMesaUI|BlackMesaUI.so|BlackMesaUI|$L/blackmesaui/obj_$V"
)
for p in "${pairs[@]}"; do
  IFS='|' read -r name so map objs <<< "$p"
  if [ $# -gt 0 ] && ! printf '%s\n' "$@" | grep -qx "$name"; then continue; fi
  ls $objs/*.o >/dev/null 2>&1 || continue
  mapf=$MAPS/$map.lnx.map$MAPEXT
  [ -f "$mapf" ] || mapf=$MAPS/$map.lnx.map.r3
  for hi in "" _hi; do
    conf=0; [ -n "$hi" ] && conf=0.9
    "$PYBIN" "$HERE/fnmatch_named.py" --quiet $SEARCH_FLAG $FNFLAGS --retail-map "$mapf" \
      --min-conf $conf --json "${V}_$name$hi.json" "$R/$so" $objs > /dev/null &
  done
done
wait
"$PYBIN" "$HERE/summarize.py" $(ls -1 ${V}_*.json | sort)
