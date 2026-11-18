#!/bin/bash
# Client materialsystem.so metric: build the non-dedicated configuration (materialsystem_linux32.mak,
# variant c) and match it through the symbol survey's name map (stripped module).
# usage: client.sh <tag>   -> obj_logs/res/<tag>.json
# Needs a fnmatch_named.py with --retail-map (bms-build); taken from that branch until it is merged.
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
MAP=${MAP:-/Volumes/Storage/sco/bms-survey/symbols/out/26713286/materialsystem.lnx.map}
M=$SRC/devtools/bytematch/bms/linux/fnmatch_named.py
if ! grep -q -- "--retail-map" "$M"; then
  M=$(mktemp -d)/fnmatch_named.py
  git show bms-build:devtools/bytematch/bms/linux/fnmatch_named.py > "$M"
fi
rm -rf materialsystem/obj_c materialsystem/shaderlib/obj_c
MAKEVARS_EXTRA="BASE_CXXFLAGS=-std=${STD:-gnu++11}" JOBS=${JOBS:-6} devtools/bytematch/bms/linux/build_batch.sh c materialsystem:materialsystem_linux32.mak
MAKEVARS_EXTRA="BASE_CXXFLAGS=-std=${STD:-gnu++11}" JOBS=${JOBS:-6} devtools/bytematch/bms/linux/build_batch.sh c materialsystem/shaderlib:shaderlib_linux32.mak > /dev/null
mkdir -p obj_logs/res
devtools/bytematch/.venv-bms/bin/python "$M" --quiet --no-search --retail-map "$MAP" --json obj_logs/res/$1.json \
  $R/bin/materialsystem.so materialsystem/obj_c materialsystem/shaderlib/obj_c/ShaderDLL.o materialsystem/shaderlib/obj_c/shaderlib_cvar.o
