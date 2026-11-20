#!/bin/bash
# Build and measure the render modules without _srv twins (stripped; names from the symbol
# survey's maps). usage: render.sh <tag> [module ...]     modules: togl shaderapidx9 dbg dx9
# (default all). Env: NOBUILD=1 (measure existing objects), JOBS (default 3),
# BASE (directory with <module>.json of an earlier run, for per-object deltas).
# Results: obj_logs/res/<tag>/<module>.json and a per-object table per module.
#
# Objects: togl/obj_r, shaderapidx9/obj_r, stdshaders/obj_rd (stdshader_dbg) and obj_r
# (stdshader_dx9) plus materialsystem/shaderlib/obj_c (shaderlib.a, client configuration).
# Static libraries owned by other lanes (tier1, tier2, mathlib, bitmap, bzip2) are not measured.
# Builds use devtools/bytematch/bms/linux/build_batch.sh (projects' own GCC_ExtraCompilerFlags).
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"
export PATH="$HERE/bin:$PATH"
TAG=$1; shift
MODS=${*:-togl shaderapidx9 dbg dx9}
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
S=/Volumes/Storage/sco/bms-survey/symbols/out/26713286
RB=${RB:-$SRC/devtools/bytematch/bms/linux}
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
# strict matcher (target + literal checks): bms-symbols-r3's fnmatch_named.py, exported to obj_logs until
# bms-xengine carries it; FNM=<path> overrides
S3=$SRC/obj_logs/fnmatch_named_strict.py
FNM=${FNM:-$( [ -f "$S3" ] && echo "$S3" || echo "$RB/fnmatch_named.py" )}
export SRC JOBS=${JOBS:-2} FASTAS=${FASTAS:-1}

build() { [ -n "$NOBUILD" ] && return; rm -rf "$1/obj_$2"; "$RB/build_batch.sh" "$2" "$1:$3"
  grep -E ' error:' "obj_logs/build_$(echo $1 | tr / _)_$2.log" | sed 's|/workspace/src/||' | sort -u | head -15; }

for m in $MODS; do
  case $m in
    togl) build togl r togl_linux32.mak
      lib=libtogl; objs="togl/obj_r" ;;
    shaderapidx9) build materialsystem/shaderapidx9 r shaderapidx9_linux32.mak
      lib=shaderapidx9; objs="materialsystem/shaderapidx9/obj_r" ;;
    dbg|dx9)
      [ -z "$NOBUILD" ] && [ -z "$SHADERLIB_BUILT" ] && { build materialsystem/shaderlib c shaderlib_linux32.mak; SHADERLIB_BUILT=1; }
      if [ $m = dbg ]; then build materialsystem/stdshaders rd stdshader_dbg_linux32.mak; objs=materialsystem/stdshaders/obj_rd
      else build materialsystem/stdshaders r stdshader_dx9_linux32.mak; objs=materialsystem/stdshaders/obj_r; fi
      lib=stdshader_$m; objs="$objs materialsystem/shaderlib/obj_c" ;;
    *) echo "unknown module $m"; exit 1 ;;
  esac
  mkdir -p obj_logs/res/$TAG
  echo "== $lib"
  $PY "$FNM" --quiet --no-search --retail-map "$("$HERE/maps/merged.sh" $lib)" \
    --json obj_logs/res/$TAG/$m.json $R/$lib.so $objs | sed -n '1p;3p'
  $PY "$SRC/devtools/bytematch/bms/matsys/tu_summary.py" obj_logs/res/$TAG/$m.json \
    ${BASE:+$BASE/$m.json} | grep -v "100.0   100.0"
done
