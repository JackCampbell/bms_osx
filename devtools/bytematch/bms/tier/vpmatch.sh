#!/bin/bash
# Lane metric for vphysics and the ivp libraries against retail vphysics_srv.so.
# usage: vpmatch.sh <variant> [old variant]  -> obj_logs/res/<variant>_{ivp,vphysics}.json
#   with an old variant, also lists per-function gains and losses (small/regress.py).
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"
V=$1
PY=devtools/bytematch/.venv-bms/bin/python
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/vphysics_srv.so
mkdir -p obj_logs/res
$PY devtools/bytematch/bms/linux/fnmatch_named.py --quiet --no-search --json obj_logs/res/${V}_ivp.json $R \
  ivp/ivp_physics/obj_$V ivp/ivp_compact_builder/obj_$V ivp/havana/obj_$V \
  ivp/havana/havok/hk_base/obj_$V ivp/havana/havok/hk_math/obj_$V > /dev/null &
$PY devtools/bytematch/bms/linux/fnmatch_named.py --quiet --no-search --json obj_logs/res/${V}_vphysics.json $R \
  vphysics/obj_$V > /dev/null &
wait
$PY devtools/bytematch/bms/linux/summarize.py obj_logs/res/${V}_ivp.json obj_logs/res/${V}_vphysics.json
[ -n "${2:-}" ] && $PY devtools/bytematch/bms/small/regress.py obj_logs/res/${2}_ obj_logs/res/${V}_
exit 0
