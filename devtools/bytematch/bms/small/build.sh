#!/bin/bash
# Build the bms-small-r2 modules (or some groups) with recipe r3 + -std=gnu++11 + FASTAS=1
# into <proj>/obj_<var>/.
# usage: build.sh <var> [libs|ded|phys|support|client|client_support|<proj_dir:makefile> ...]
#   libs           _srv: datacache studiorender soundemittersystem scenefilecache shaderapiempty replay
#   ded            _srv: dedicated dedicated_main
#   support        _srv: tier1 appframework mathlib tier2 tier3 vpklib
#   phys           _srv: ivp (5 libraries) and vphysics
#   client         client twins: filesystem launcher launcher_main
#   client_support client: tier1 appframework mathlib tier2 tier3 vpklib
# Env: JOBS (default 2), CPUS (default 2), FASTAS (default 1), STD (default gnu++11).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
LIN="$HERE/../linux"
ARCH=${ARCH:--m32 -march=i686 -msse -mfpmath=sse}
EXTRA=${EXTRA:--fPIC -finline-functions -fno-tree-vectorize}
LOGS=${LOGS:-$SRC/obj_logs}
STD=${STD:-gnu++11}
V=$1; shift
groups=("$@")
[ ${#groups[@]} -eq 0 ] && groups=(libs ded support phys)
args=()
for g in "${groups[@]}"; do
  case $g in
    libs) args+=(datacache:datacache_linux32_srv.mak studiorender:studiorender_linux32_srv.mak
                 soundemittersystem:soundemittersystem_linux32_srv.mak scenefilecache:scenefilecache_linux32_srv.mak
                 materialsystem/shaderapiempty:shaderapiempty_linux32_srv.mak replay:replay_linux32_srv.mak) ;;
    ded) args+=(dedicated:dedicated_linux32_srv.mak dedicated_main:dedicated_main_linux32_srv.mak) ;;
    support) args+=(tier1:tier1_linux32_srv.mak appframework:appframework_linux32_srv.mak mathlib:mathlib_linux32_srv.mak
                    tier2:tier2_linux32_srv.mak tier3:tier3_linux32_srv.mak vpklib:vpklib_linux32_srv.mak) ;;
    phys) args+=(ivp/ivp_physics:ivp_physics_linux32_srv.mak ivp/ivp_compact_builder:ivp_compactbuilder_linux32_srv.mak
                 ivp/havana:havana_constraints_linux32_srv.mak ivp/havana/havok/hk_base:hk_base_linux32_srv.mak
                 ivp/havana/havok/hk_math:hk_math_linux32_srv.mak vphysics:vphysics_linux32_srv.mak) ;;
    client) args+=(filesystem:filesystem_stdio_linux32.mak launcher:launcher_linux32.mak
                   launcher_main:launcher_main_linux32.mak) ;;
    client_support) args+=(tier1:tier1_linux32.mak appframework:appframework_linux32.mak mathlib:mathlib_linux32.mak
                           tier2:tier2_linux32.mak tier3:tier3_linux32.mak vpklib:vpklib_linux32.mak) ;;
    *) args+=("$g") ;;
  esac
done
mkdir -p "$LOGS"
for pm in "${args[@]}"; do
  p=${pm%%:*}; m=${pm#*:}
  log="$LOGS/build_$(echo "$p" | tr / _)_$V.log"
  start=$(date +%s)
  own=$(python3 "$LIN/plan.py" --src "$SRC" --flags "$p" "$m")
  MAKEVARS="ARCH_FLAGS='$ARCH' BASE_CXXFLAGS=-std=$STD ${MAKEVARS_EXTRA:-}" \
    JOBS="${JOBS:-2}" CPUS="${CPUS:-2}" FASTAS="${FASTAS:-1}" \
    "$HERE/build_proj_fast.sh" "$SRC" "$p" "$m" "$V" $own $EXTRA > "$log" 2>&1 || true
  n=$(ls "$SRC/$p/obj_$V"/*.o 2>/dev/null | wc -l)
  errs=$(grep -cE '^make: \*\*\* ' "$log" || true)
  echo "$p ($m): $n objects, $errs failed TUs, $(( $(date +%s) - start ))s"
done
