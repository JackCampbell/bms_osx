#!/bin/bash
# Full materialsystem rebuild + metric. usage: full.sh <tag> [baseline json]
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"
rm -rf materialsystem/obj_r3
JOBS=${JOBS:-6} devtools/bytematch/bms/linux/build_batch.sh r3 materialsystem:materialsystem_linux32.mak
grep -E ' error:' obj_logs/build_materialsystem_r3.log | sed 's|/workspace/src/||' | head -20
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
mkdir -p obj_logs/res
devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/linux/fnmatch_named.py --quiet --no-search --json obj_logs/res/$1.json $R/bin/materialsystem_srv.so materialsystem/obj_r3 | head -1
[ -n "$2" ] && devtools/bytematch/.venv-bms/bin/python "$HERE/tu_summary.py" obj_logs/res/$1.json "$2" | grep -v "100.0   100.0"
