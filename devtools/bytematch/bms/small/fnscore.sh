#!/bin/bash
# Score trial objects for one function against retail: size and number of changed instruction
# lines in fndiff.py's normalized diff (0 = shape-identical).
# usage: fnscore.sh <retail.so> <mangled_name> <obj.o>...
HERE=$(cd "$(dirname "$0")" && pwd)
PY=$HERE/../../.venv-bms/bin/python
R=$1; M=$2; shift 2
for o in "$@"; do
  sz=$(/opt/homebrew/opt/llvm/bin/llvm-readelf -sW "$o" 2>/dev/null | awk -v m="$M" '$8 == m && $4 == "FUNC" {print $3}')
  n=$("$PY" "$HERE/fndiff.py" "$o" "$R" "$M" 0 2>/dev/null | grep -c '^[-+][^-+]')
  echo "$o size=${sz:-none} changed=$n"
done
