#!/bin/bash
# Match every built project of variant <var> against its named retail _srv module.
# usage: match_all.sh <var>   -> res/<var>_<name>.json, then summary table
# Env: SRC (tree root, default this checkout), RES (result dir, default $SRC/obj_logs/res),
#      PY (python with requirements.txt installed; default devtools/bytematch/.venv-bms).
HERE=$(cd "$(dirname "$0")" && pwd)
V=$1
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
L=${SRC:-$(cd "$HERE/../../../.." && pwd)}
RES=${RES:-$L/obj_logs/res}
PYBIN=${PY:-$HERE/../../.venv-bms/bin/python}
PY="$PYBIN $HERE/fnmatch_named.py --quiet --no-search"
mkdir -p "$RES"
cd "$RES"
pairs=(
  "tier0|bin/libtier0_srv.so|$L/tier0/obj_$V"
  "vstdlib|bin/libvstdlib_srv.so|$L/vstdlib/obj_$V"
  "tier1_in_dedicated|bin/dedicated_srv.so|$L/tier1/obj_$V"
  "tier1_in_engine|bin/engine_srv.so|$L/tier1/obj_$V"
  "mathlib_in_engine|bin/engine_srv.so|$L/mathlib/obj_$V"
  "datacache|bin/datacache_srv.so|$L/datacache/obj_$V"
  "studiorender|bin/studiorender_srv.so|$L/studiorender/obj_$V"
  "soundemittersystem|bin/soundemittersystem_srv.so|$L/soundemittersystem/obj_$V"
  "scenefilecache|bin/scenefilecache_srv.so|$L/scenefilecache/obj_$V"
  "shaderapiempty|bin/shaderapiempty_srv.so|$L/materialsystem/shaderapiempty/obj_$V"
  "dedicated|bin/dedicated_srv.so|$L/dedicated/obj_$V"
  "materialsystem|bin/materialsystem_srv.so|$L/materialsystem/obj_$V"
  "vphysics|bin/vphysics_srv.so|$L/vphysics/obj_$V"
  "ivp|bin/vphysics_srv.so|$L/ivp/ivp_physics/obj_$V $L/ivp/ivp_compact_builder/obj_$V $L/ivp/havana/obj_$V $L/ivp/havana/havok/hk_base/obj_$V $L/ivp/havana/havok/hk_math/obj_$V"
  "engine_srv|bin/engine_srv.so|$L/engine/obj_$V"
)
for p in "${pairs[@]}"; do
  IFS='|' read -r name so objs <<< "$p"
  ls $objs >/dev/null 2>&1 || continue
  $PY --json "${V}_$name.json" "$R/$so" $objs > /dev/null &
done
wait
"$PYBIN" "$HERE/summarize.py" ${V}_*.json
