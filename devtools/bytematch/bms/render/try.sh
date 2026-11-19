#!/bin/bash
# Rebuild one stdshader_dx9 TU and print, per symbol regex, the size and number of differing
# lines against retail. usage: try.sh <tu> <symbol regex> [--at 0xADDR] ...
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
tu=$1; shift
JOBS=${JOBS:-3} "$HERE/tu.sh" dx9 "$tu" > /tmp/try_$$.log 2>&1
grep -E 'error|FAILED' /tmp/try_$$.log | head -20
while [ $# -gt 0 ]; do
  sym=$1; shift; at=()
  if [ "$1" = "--at" ]; then at=(--at "$2"); shift 2; fi
  out=$($PY "$HERE/fdiff.py" -m dx9 --mask "${at[@]}" "$SRC/materialsystem/stdshaders/obj_r/$tu.o" "$sym" 2>&1)
  echo "$(echo "$out" | head -1 | grep -o 'ours=[0-9]* retail=[0-9]*') diffs=$(echo "$out" | grep -c '^  \*') $sym"
done
rm -f /tmp/try_$$.log
