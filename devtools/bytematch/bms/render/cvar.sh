#!/bin/bash
# Compile one TU variant with extra gcc flags (cc1.sh) and score it with the strict matcher, keeping
# the object as obj_logs/cc1/<tu>/<tag>.o. Variants run one after another (cc1.sh's output path is fixed).
# usage: cvar.sh <togl|shaderapidx9|dbg|dx9|shaderlib> <tu> <tag> [extra gcc flags...]
# Env: BASE (result json to compare per function, e.g. obj_logs/res/r21a/togl.json), SCORE_ONLY=1.
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"
m=$1; t=$2; tag=$3; shift 3
case $m in
  togl) L=libtogl ;; shaderapidx9) L=shaderapidx9 ;; dbg) L=stdshader_dbg ;; dx9|shaderlib) L=stdshader_dx9 ;;
  *) echo "unknown module $m"; exit 1 ;;
esac
D=obj_logs/cc1/$t
if [ -z "$SCORE_ONLY" ]; then
  "$HERE/cc1.sh" "$m" "$t" "$@" >/dev/null && cp "$D/$t.o" "$D/$tag.o" || { echo "compile failed"; exit 1; }
fi
S3=$SRC/obj_logs/fnmatch_named_strict.py
FNM=${FNM:-$( [ -f "$S3" ] && echo "$S3" || echo "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" )}
mkdir -p "$D/tmp_$tag" && cp "$D/$tag.o" "$D/tmp_$tag/$t.o"
"$SRC/devtools/bytematch/.venv-bms/bin/python" "$FNM" --quiet --no-search --retail-map "$("$HERE/maps/merged.sh" $L)" \
  --json "$D/$tag.json" /Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/$L.so "$D/tmp_$tag/$t.o" | sed -n '1p;3p'
rm -rf "$D/tmp_$tag"
"$SRC/devtools/bytematch/.venv-bms/bin/python" "$SRC/devtools/bytematch/bms/matsys/tu_summary.py" "$D/$tag.json" ${BASE:+$BASE} | tail -n +1
