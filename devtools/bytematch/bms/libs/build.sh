#!/bin/bash
# Build the bms-libs modules (or a subset) with recipe r3 into <proj>/obj_<var>/.
# usage: build.sh <var> [module ...]        modules: datacache studiorender soundemittersystem
#                                           scenefilecache shaderapiempty replay
# replay uses the /dedicated (_srv) makefile: replay_srv.so is a separate DEDICATED build.
HERE=$(cd "$(dirname "$0")" && pwd)
V=$1; shift
mods=("$@")
[ ${#mods[@]} -eq 0 ] && mods=(datacache studiorender soundemittersystem scenefilecache shaderapiempty replay)
args=()
for m in "${mods[@]}"; do
  case $m in
    shaderapiempty) args+=(materialsystem/shaderapiempty:shaderapiempty_linux32.mak);;
    replay) args+=(replay:replay_linux32_srv.mak);;
    *) args+=("$m:${m}_linux32.mak");;
  esac
done
JOBS=${JOBS:-4} "$HERE/../linux/build_batch.sh" "$V" "${args[@]}"
