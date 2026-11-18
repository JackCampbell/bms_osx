#!/bin/bash
# Regenerate the ivp + vphysics makefiles with the tree's vpc_linux, build all six projects
# with recipe r3 and match them against bin/vphysics_srv.so.
# usage: build.sh <variant> [--no-vpc] [--only <proj_dir:makefile> ...]
#   -> obj_logs/res/<variant>_{ivp,vphysics}.json and a summary table
# Env: JOBS (default 6), SRC (tree root, default this checkout), MAKEVARS_EXTRA (extra make
#      variables; default BASE_CXXFLAGS=-std=gnu++0x, see requests/vphysics-gnu-dialect.patch;
#      set it to an empty string to build with the tree's makefile_base_posix.mak as is).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
V=$1; shift
VPC=1
PROJS=(ivp/ivp_physics:ivp_physics_linux32.mak ivp/ivp_compact_builder:ivp_compactbuilder_linux32.mak
       ivp/havana:havana_constraints_linux32.mak ivp/havana/havok/hk_base:hk_base_linux32.mak
       ivp/havana/havok/hk_math:hk_math_linux32.mak vphysics:vphysics_linux32.mak)
while [ $# -gt 0 ]; do
  case $1 in
    --no-vpc) VPC=0; shift ;;
    --only) shift; PROJS=("$@"); break ;;
    *) echo "unknown arg $1"; exit 2 ;;
  esac
done
if [ $VPC = 1 ]; then
  docker run --rm --platform linux/amd64 -v "$SRC":/workspace/src \
    -v "$HERE/../linux/fake_cpuinfo":/proc/cpuinfo:ro -w /workspace/src \
    registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 \
    ./devtools/bin/vpc_linux /linux32 /f +ivp_physics +ivp_compactbuilder +hk_base +hk_math \
      +havana_constraints +vphysics > /dev/null
fi
MAKEVARS_EXTRA=${MAKEVARS_EXTRA-BASE_CXXFLAGS=-std=gnu++0x} JOBS=${JOBS:-6} SRC="$SRC" \
  "$HERE/../linux/build_batch.sh" "$V" "${PROJS[@]}"
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/vphysics_srv.so
PY="$HERE/../../.venv-bms/bin/python"
RES=$SRC/obj_logs/res; mkdir -p "$RES"
L=$SRC
"$PY" "$HERE/../linux/fnmatch_named.py" --quiet --no-search --json "$RES/${V}_vphysics.json" "$R" \
  "$L/vphysics/obj_$V" > /dev/null &
"$PY" "$HERE/../linux/fnmatch_named.py" --quiet --no-search --json "$RES/${V}_ivp.json" "$R" \
  "$L/ivp/ivp_physics/obj_$V" "$L/ivp/ivp_compact_builder/obj_$V" "$L/ivp/havana/obj_$V" \
  "$L/ivp/havana/havok/hk_base/obj_$V" "$L/ivp/havana/havok/hk_math/obj_$V" > /dev/null &
wait
(cd "$RES" && "$PY" "$HERE/../linux/summarize.py" "${V}_ivp.json" "${V}_vphysics.json")
