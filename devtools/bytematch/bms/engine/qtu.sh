#!/bin/bash
# Recompile a few engine TUs into engine/obj_<var> (made by incbuild.sh or a full build) for quick
# experiments, then fdiff one function against retail.
# usage: [MAK=engine_linux32.mak] [RMAP=map] qtu.sh <var> <tu> [<tu> ...] [-- <obj> <symbol-regex>]
cd "$(dirname "$0")/../../../.."
V=$1; shift
TUS=(); while [ $# -gt 0 ] && [ "$1" != -- ]; do TUS+=("$1"); shift; done; [ "${1:-}" = -- ] && shift
for t in "${TUS[@]}"; do rm -f engine/obj_$V/$t.o; done
devtools/bytematch/bms/headers/quick_tu.sh . "$V" engine "${MAK:-engine_linux32_srv.mak}" "" "${TUS[@]}"
if [ $# -ge 2 ]; then
  R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/engine${RETAIL_SUFFIX-_srv}.so
  devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/engine/fdiff.py "$R" "engine/obj_$V/$1.o" "$2" ${3:-60}
fi
