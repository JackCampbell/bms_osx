#!/bin/bash
# Build the client objects from an APFS clone of the tree so edits can continue during the build.
# usage: snapbuild.sh <variant> [makefile] [-- obj.o ...]
#   default makefile: client_linux32_hl2mp.mak; objects end up in game/client/obj_<variant>/,
#   the log in obj_logs/. With "-- obj.o ...", only those objects are rebuilt (into an existing
#   obj_<variant>/, others kept), for quick per-TU iterations.
# Env: SNAPROOT (default ~/.cache/bms-client-snap), JOBS (default 6), STD (default gnu++11),
#      PCH (1: force-include cbase.h per pch_targets.py), PATCHES (space-separated
#      patch files applied to the clone only, e.g. request patches for game/shared).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
VAR=$1; shift
MAK=client_linux32_hl2mp.mak
if [ $# -gt 0 ] && [ "$1" != "--" ]; then MAK=$1; shift; fi
ONLY=()
if [ $# -gt 0 ] && [ "$1" = "--" ]; then shift; ONLY=("$@"); fi
SNAP=${SNAPROOT:-$HOME/.cache/bms-client-snap}/$VAR
rm -rf "$SNAP"; mkdir -p "$SNAP/utils"
cd "$TREE"
for d in common public game devtools thirdparty vgui2 vpc_scripts; do cp -cRp "$d" "$SNAP/"; done
cp -cRp utils/common utils/lzma "$SNAP/utils/"
find "$SNAP/game" -maxdepth 3 -type d -name 'obj_*' -prune -exec rm -rf {} +
for p in ${PATCHES:-}; do patch -s -d "$SNAP" -p1 < "$p"; done
if [ "${PCH:-1}" = 1 ]; then
  python3 "$HERE/pch_targets.py" "$SNAP/game/client/$MAK" "$SNAP/game/client/client_base.vpc" \
    "$SNAP/vpc_scripts/source_dll_posix_base.vpc" >> "$SNAP/game/client/$MAK"
  touch -r "$TREE/game/client/$MAK" "$SNAP/game/client/$MAK"
fi
export MAKEVARS_EXTRA="BASE_CXXFLAGS=-std=${STD:-gnu++11} ${MAKEVARS_EXTRA:-}"
if [ ${#ONLY[@]} -gt 0 ] && [ -d "$TREE/game/client/obj_$VAR" ]; then
  cp -cRp "$TREE/game/client/obj_$VAR" "$SNAP/game/client/"
  for o in "${ONLY[@]}"; do rm -f "$SNAP/game/client/obj_$VAR/$o" "$SNAP/game/client/obj_$VAR/${o%.o}.P"; done
elif [ ${#ONLY[@]} -gt 0 ]; then
  export TARGET="${ONLY[*]/#/obj_$VAR/}"
fi
JOBS=${JOBS:-6} SRC="$SNAP" LOGS="$TREE/obj_logs" "$TREE/devtools/bytematch/bms/linux/build_batch.sh" "$VAR" "game/client:$MAK" || true
mkdir -p "$TREE/game/client/obj_$VAR"
cp -cRp "$SNAP/game/client/obj_$VAR/." "$TREE/game/client/obj_$VAR/"
rm -rf "$SNAP"
