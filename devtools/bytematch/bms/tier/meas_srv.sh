#!/bin/bash
# Match the lane's tier1 (+ interfaces) objects against every retail _srv module that links them,
# plus tier0/vstdlib against their own modules. usage: meas_srv.sh <var> <label> [base]
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
V=$1; L=$2; BASE=$3
B=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
FN="$PY $SRC/devtools/bytematch/bms/linux/fnmatch_named.py --quiet --no-search"
RES=$SRC/obj_logs/res
objs="$SRC/tier1/obj_$V"
[ -d "$SRC/interfaces/obj_$V" ] && objs="$objs $SRC/interfaces/obj_$V"
names=()
for so in $B/bin/*_srv.so $B/bms/bin/server_srv.so; do
  m=$(basename $so .so)
  case $m in libtier0_srv) o="$SRC/tier0/obj_$V" ;; libvstdlib_srv) o="$SRC/vstdlib/obj_$V $objs" ;; *) o="$objs" ;; esac
  $FN --json "$RES/${L}_srv_$m.json" $so $o > /dev/null &
  names+=("$m")
done
wait
cd "$RES"
files=(); for n in "${names[@]}"; do [ -n "$BASE" ] && files+=("${BASE}_srv_$n.json"); files+=("${L}_srv_$n.json"); done
"$PY" "$SRC/devtools/bytematch/bms/linux/summarize.py" "${files[@]}"
if [ -n "$BASE" ]; then
  for n in "${names[@]}"; do echo "-- $n: $("$PY" "$HERE/regress.py" "${BASE}_srv_$n.json" "${L}_srv_$n.json" | head -1)"; done
fi
