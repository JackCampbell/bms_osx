#!/bin/bash
# Build the bms-small-r2 modules (or some groups) with recipe r3 plus -std=gnu++0x into
# <proj>/obj_<var>/. Apply overlay.sh first and copy the makefiles (see the lane report).
# usage: build.sh <var> [libs|ded|phys|support|<proj_dir:makefile> ...]   (default: all groups)
#   libs     datacache studiorender soundemittersystem scenefilecache shaderapiempty replay(_srv)
#   ded      dedicated filesystem launcher dedicated_main launcher_main
#   support  tier1 appframework mathlib tier2 tier3 vpklib (for the dedicated/launcher reports)
#   phys     ivp (5 libraries) and vphysics
# Env: JOBS (default 6).
HERE=$(cd "$(dirname "$0")" && pwd)
V=$1; shift
groups=("$@")
[ ${#groups[@]} -eq 0 ] && groups=(libs ded support phys)
args=()
for g in "${groups[@]}"; do
  case $g in
    libs) args+=(datacache:datacache_linux32.mak studiorender:studiorender_linux32.mak
                 soundemittersystem:soundemittersystem_linux32.mak scenefilecache:scenefilecache_linux32.mak
                 materialsystem/shaderapiempty:shaderapiempty_linux32.mak replay:replay_linux32_srv.mak) ;;
    ded) args+=(dedicated:dedicated_linux32.mak filesystem:filesystem_stdio_linux32.mak
                launcher:launcher_linux32.mak dedicated_main:dedicated_main_linux32_srv.mak
                launcher_main:launcher_main_linux32.mak) ;;
    support) args+=(tier1:tier1_linux32.mak appframework:appframework_linux32.mak mathlib:mathlib_linux32.mak
                    tier2:tier2_linux32.mak tier3:tier3_linux32.mak vpklib:vpklib_linux32.mak) ;;
    phys) args+=(ivp/ivp_physics:ivp_physics_linux32.mak ivp/ivp_compact_builder:ivp_compactbuilder_linux32.mak
                 ivp/havana:havana_constraints_linux32.mak ivp/havana/havok/hk_base:hk_base_linux32.mak
                 ivp/havana/havok/hk_math:hk_math_linux32.mak vphysics:vphysics_linux32.mak) ;;
    *) args+=("$g") ;;
  esac
done
MAKEVARS_EXTRA=${MAKEVARS_EXTRA-BASE_CXXFLAGS=-std=gnu++0x} JOBS=${JOBS:-6} \
  "$HERE/../linux/build_batch.sh" "$V" "${args[@]}"
