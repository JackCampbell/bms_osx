#!/bin/bash
# Print the name map for a render module: the symbol survey's map with the render lane's corrections
# (render/maps/<lib>.fix) and this lane's (render-gb/maps/<lib>.fix) overlaid. usage: merged.sh <lib>
# Base map: the round-3g survey map (<lib>.lnx.map.r3g); MAPV=r3f/r3e/r3d/r3c/r3b/r3/r2 selects older maps.
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../../.." && pwd)
S=/Volumes/Storage/sco/bms-survey/symbols/out/26713286
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
RM=$HERE/../../render/maps
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
lib=$1
mkdir -p "$SRC/obj_logs/maps"
case ${MAPV:-r3g} in
  r2) base=$("$RM/merged.sh" "$lib"); out=$SRC/obj_logs/maps/$lib.gb.lnx.map ;;
  r3|r3b|r3c|r3d|r3e|r3f|r3g)
     v=${MAPV:-r3g}
     base=$S/$lib.lnx.map.$v; out=$SRC/obj_logs/maps/$lib.gb.lnx.map.$v
     rfix=$RM/$lib.fix
     if [ -f "$rfix" ]; then
       mid=$SRC/obj_logs/maps/$lib.render.lnx.map.$v
       if [ ! -f "$mid" ] || [ ! "$rfix" -ot "$mid" ] || [ "$base" -nt "$mid" ]; then
         "$PY" "$RM/mergemap.py" "$base" "$rfix" "$R/$lib.so" "$mid.tmp" && mv "$mid.tmp" "$mid"
       fi
       base=$mid
     fi ;;
  *) echo "unknown MAPV=$MAPV" >&2; exit 1 ;;
esac
fix=$HERE/$lib.fix
[ -f "$fix" ] || { echo "$base"; exit 0; }
if [ ! -f "$out" ] || [ ! "$fix" -ot "$out" ] || [ "$base" -nt "$out" ]; then
  "$PY" "$RM/mergemap.py" "$base" "$fix" "$R/$lib.so" "$out.tmp" && mv "$out.tmp" "$out"
fi
echo "$out"
