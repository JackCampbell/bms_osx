#!/bin/bash
# Print the name map to use for a render module: the symbol survey's map with this lane's
# corrections (maps/<lib>.fix) overlaid, regenerated under obj_logs/maps/ when needed.
# usage: merged.sh <lib>   (e.g. stdshader_dx9)
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../../.." && pwd)
S=/Volumes/Storage/sco/bms-survey/symbols/out/26713286
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
lib=$1
fix=$HERE/$lib.fix
[ -f "$fix" ] || { echo "$S/$lib.lnx.map"; exit 0; }
out=$SRC/obj_logs/maps/$lib.lnx.map
if [ ! -f "$out" ] || [ ! "$fix" -ot "$out" ] || [ "$S/$lib.lnx.map" -nt "$out" ]; then
  mkdir -p "$(dirname "$out")"
  "$SRC/devtools/bytematch/.venv-bms/bin/python" "$HERE/mergemap.py" "$S/$lib.lnx.map" "$fix" "$R/$lib.so" "$out.tmp" && mv "$out.tmp" "$out"
fi
echo "$out"
