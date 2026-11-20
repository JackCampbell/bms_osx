#!/bin/bash
# Rebuild single TUs of a render module and match them against its retail name map.
# usage: tu.sh <togl|shaderapidx9|dbg|dx9|shaderlib> <tu basename> [...]
# Env: JOBS (default 3), BASE (earlier render.sh result json, for per-function regressions).
# Objects go to the same obj_<variant> dirs as render.sh.
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"
export PATH="$HERE/bin:$PATH"
export FASTAS=${FASTAS:-1}
RB=${RB:-$SRC/devtools/bytematch/bms/linux}
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
# strict matcher (target + literal checks): bms-symbols-r3's fnmatch_named.py, exported to obj_logs until
# bms-xengine carries it; FNM=<path> overrides
S3=$SRC/obj_logs/fnmatch_named_strict.py
FNM=${FNM:-$( [ -f "$S3" ] && echo "$S3" || echo "$RB/fnmatch_named.py" )}
m=$1; shift
case $m in
  togl) P=togl; M=togl_linux32.mak; V=r; L=libtogl ;;
  shaderapidx9) P=materialsystem/shaderapidx9; M=shaderapidx9_linux32.mak; V=r; L=shaderapidx9 ;;
  dbg) P=materialsystem/stdshaders; M=stdshader_dbg_linux32.mak; V=rd; L=stdshader_dbg ;;
  dx9) P=materialsystem/stdshaders; M=stdshader_dx9_linux32.mak; V=r; L=stdshader_dx9 ;;
  shaderlib) P=materialsystem/shaderlib; M=shaderlib_linux32.mak; V=c; L=stdshader_dx9 ;;
  *) echo "unknown module $m"; exit 1 ;;
esac
own=$(python3 "$RB/plan.py" --src "$SRC" --flags "$P" "$M")
t=""; objs=""
for x in "$@"; do x=${x%.cpp}; x=${x%.o}; rm -f "$P/obj_$V/$x.o"; t="$t obj_$V/$x.o"; objs="$objs $P/obj_$V/$x.o"; done
mkdir -p obj_logs/tu
log=obj_logs/tu/render_$m.log
TARGET="$t" JOBS=${JOBS:-2} MAKEVARS="ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' BASE_CXXFLAGS=-std=gnu++11" \
  "$RB/build_proj.sh" "$SRC" "$P" "$M" "$V" $own -fPIC -finline-functions -fno-tree-vectorize > "$log" 2>&1
grep -E ' error:' "$log" | sed 's|/workspace/src/||' | sort -u | head -40
ok=""
for o in $objs; do [ -f "$o" ] && ok="$ok $o" || echo "FAILED $o"; done
[ -z "$ok" ] && exit 1
$PY "$FNM" --quiet --no-search --retail-map "$("$HERE/maps/merged.sh" $L)" \
  --json obj_logs/tu/last.json /Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/$L.so $ok | sed -n '1p;3p'
$PY "$SRC/devtools/bytematch/bms/matsys/tu_summary.py" obj_logs/tu/last.json ${BASE:+$BASE}
