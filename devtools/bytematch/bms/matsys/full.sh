#!/bin/bash
# Full materialsystem rebuild + metric. usage: full.sh <tag> [baseline json]
# Env: VAR (object variant, default s), MAK (default materialsystem_linux32_srv.mak: the retail
#      _srv module is the VPC /dedicated configuration: -DDEDICATED, no USE_SDL).
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"
VAR=${VAR:-s}
MAK=${MAK:-materialsystem_linux32_srv.mak}
rm -rf materialsystem/obj_$VAR
MAKEVARS_EXTRA="BASE_CXXFLAGS=-std=${STD:-gnu++11}" JOBS=${JOBS:-6} devtools/bytematch/bms/linux/build_batch.sh $VAR materialsystem:$MAK
# shaderlib: only ShaderDLL.cpp and shaderlib_cvar.cpp are linked into materialsystem
rm -rf materialsystem/shaderlib/obj_$VAR
MAKEVARS_EXTRA="BASE_CXXFLAGS=-std=${STD:-gnu++11}" JOBS=${JOBS:-6} devtools/bytematch/bms/linux/build_batch.sh $VAR materialsystem/shaderlib:shaderlib_linux32_srv.mak > /dev/null
grep -E ' error:' obj_logs/build_materialsystem_$VAR.log | sed 's|/workspace/src/||' | head -20
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
mkdir -p obj_logs/res
devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/linux/fnmatch_named.py --quiet --no-search --json obj_logs/res/$1.json $R/bin/materialsystem_srv.so materialsystem/obj_$VAR \
  materialsystem/shaderlib/obj_$VAR/ShaderDLL.o materialsystem/shaderlib/obj_$VAR/shaderlib_cvar.o | head -1
[ -n "$2" ] && devtools/bytematch/.venv-bms/bin/python "$HERE/tu_summary.py" obj_logs/res/$1.json "$2" | grep -v "100.0   100.0"
