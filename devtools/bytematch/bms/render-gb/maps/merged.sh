#!/bin/bash
# Print the name map for a render module: the render lane's merged map (render/maps/merged.sh) with this
# lane's corrections (render-gb/maps/<lib>.fix) overlaid. usage: merged.sh <lib>
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../../.." && pwd)
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
lib=$1
base=$("$HERE/../../render/maps/merged.sh" "$lib")
fix=$HERE/$lib.fix
[ -f "$fix" ] || { echo "$base"; exit 0; }
out=$SRC/obj_logs/maps/$lib.gb.lnx.map
if [ ! -f "$out" ] || [ ! "$fix" -ot "$out" ] || [ "$base" -nt "$out" ]; then
  "$SRC/devtools/bytematch/.venv-bms/bin/python" "$HERE/../../render/maps/mergemap.py" "$base" "$fix" "$R/$lib.so" "$out.tmp" && mv "$out.tmp" "$out"
fi
echo "$out"
