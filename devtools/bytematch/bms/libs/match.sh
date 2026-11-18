#!/bin/bash
# Match the bms-libs modules of variant <var> against their named retail _srv modules.
# usage: match.sh <var> [module ...]   -> $RES/<var>_<module>.json, then a summary table
# Env: SRC (tree root, default this checkout), RES (default $SRC/obj_logs/res),
#      PY (python with devtools/bytematch/bms/linux/requirements.txt).
HERE=$(cd "$(dirname "$0")" && pwd)
LIN=$HERE/../linux
V=$1; shift
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
L=${SRC:-$(cd "$HERE/../../../.." && pwd)}
RES=${RES:-$L/obj_logs/res}
PYBIN=${PY:-$HERE/../../.venv-bms/bin/python}
dir() { case $1 in shaderapiempty) echo materialsystem/shaderapiempty;; *) echo "$1";; esac; }
mods=("$@")
[ ${#mods[@]} -eq 0 ] && mods=(datacache studiorender soundemittersystem scenefilecache shaderapiempty replay)
mkdir -p "$RES"
out=()
for m in "${mods[@]}"; do
  o=$L/$(dir "$m")/obj_$V
  [ -d "$o" ] || continue
  $PYBIN "$LIN/fnmatch_named.py" --quiet --no-search --json "$RES/${V}_$m.json" "$R/${m}_srv.so" "$o" > /dev/null &
  out+=("$RES/${V}_$m.json")
done
wait
"$PYBIN" "$LIN/summarize.py" "${out[@]}"
"$PYBIN" "$HERE/tus.py" "${out[@]}"
