#!/bin/bash
# Rebuild one or more materialsystem TUs (scout g++-4.8, recipe r3) and match them.
# usage: tu.sh <tu basename> [...]       e.g. tu.sh CColorCorrection cmaterialvar
# Env: VAR (object variant, default s = _srv config), BASE (baseline json for per-function deltas,
#      default obj_logs/res/matsys_last.json), PROJ (default materialsystem), MAK, RETAIL.
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
VAR=${VAR:-s}
PROJ=${PROJ:-materialsystem}
MAK=${MAK:-materialsystem_linux32_srv.mak}
RETAIL=${RETAIL:-/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/materialsystem_srv.so}
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
targets=""
objs=""
for t in "$@"; do
  t=${t%.cpp}; t=${t%.o}
  rm -f "$SRC/$PROJ/obj_$VAR/$t.o"
  targets="$targets obj_$VAR/$t.o"
  objs="$objs $SRC/$PROJ/obj_$VAR/$t.o"
done
mkdir -p "$SRC/obj_logs/tu"
log=$SRC/obj_logs/tu/$(echo "$@" | tr ' ' '_' | cut -c1-80).log
TARGET="$targets" MAKEVARS="ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' BASE_CXXFLAGS=-std=${STD:-gnu++11}" \
  "$SRC/devtools/bytematch/bms/linux/build_proj.sh" "$SRC" "$PROJ" "$MAK" "$VAR" \
  -fPIC -finline-functions -fno-tree-vectorize > "$log" 2>&1
if grep -qE ' error:|\*\*\* ' "$log"; then
  grep -E ' error:' "$log" | sed "s|/workspace/src/||" | head -30
fi
for o in $objs; do [ -f "$o" ] || { echo "MISSING $o"; exit 1; }; done
out=$SRC/obj_logs/tu/last.json
$PY "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search --json "$out" "$RETAIL" $objs | head -1
$PY "$HERE/tu_summary.py" "$out" "${BASE:-$SRC/obj_logs/res/matsys_last.json}" | sed -n '1,40p'
