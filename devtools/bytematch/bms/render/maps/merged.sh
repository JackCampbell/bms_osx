#!/bin/bash
# Print the name map to use for a render module: the symbol survey's map with this lane's
# corrections (maps/<lib>.fix) overlaid, regenerated under obj_logs/maps/ when needed.
# usage: merged.sh <lib>   (e.g. stdshader_dx9)
# Base map: the round-3f survey map (<lib>.lnx.map.r3f); MAPV=r3e / r3d / r3c / r3b / r3 / r2 select the older maps.
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../../.." && pwd)
S=/Volumes/Storage/sco/bms-survey/symbols/out/26713286
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
lib=$1
case ${MAPV:-r3f} in
  r2) base=$S/$lib.lnx.map; out=$SRC/obj_logs/maps/$lib.lnx.map ;;
  r3) base=$S/$lib.lnx.map.r3; out=$SRC/obj_logs/maps/$lib.lnx.map.r3 ;;
  r3b) base=$S/$lib.lnx.map.r3b; out=$SRC/obj_logs/maps/$lib.lnx.map.r3b ;;
  r3c) base=$S/$lib.lnx.map.r3c; out=$SRC/obj_logs/maps/$lib.lnx.map.r3c ;;
  r3d) base=$S/$lib.lnx.map.r3d; out=$SRC/obj_logs/maps/$lib.lnx.map.r3d ;;
  r3e) base=$S/$lib.lnx.map.r3e; out=$SRC/obj_logs/maps/$lib.lnx.map.r3e ;;
  *) base=$S/$lib.lnx.map.r3f; out=$SRC/obj_logs/maps/$lib.lnx.map.r3f ;;
esac
fix=$HERE/$lib.fix
[ -f "$fix" ] || { echo "$base"; exit 0; }
if [ ! -f "$out" ] || [ ! "$fix" -ot "$out" ] || [ "$base" -nt "$out" ]; then
  mkdir -p "$(dirname "$out")"
  "$SRC/devtools/bytematch/.venv-bms/bin/python" "$HERE/mergemap.py" "$base" "$fix" "$R/$lib.so" "$out.tmp" && mv "$out.tmp" "$out"
fi
echo "$out"
