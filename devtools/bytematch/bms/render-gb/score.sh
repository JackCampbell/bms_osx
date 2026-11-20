#!/bin/bash
# Size and masked differing lines of every Draw* function in the given stdshader_dx9 objects.
# usage: score.sh <obj.o> ...     Output: "<obj> <ours>/<retail> <masked lines> <symbol>" per function.
cd "$(dirname "$0")/../../../.."
PY=devtools/bytematch/.venv-bms/bin/python
for o in "$@"; do
  for s in $(/opt/homebrew/opt/llvm/bin/llvm-nm --defined-only "$o" | awk '$2=="T"{print $3}' | grep Draw); do
    d=$($PY devtools/bytematch/bms/render-gb/fdiff.py -m dx9 --mask --max 1 "$o" "^$s\$" 2>/dev/null)
    sz=$(echo "$d" | head -1 | grep -o 'ours=[0-9]* retail=[0-9]*' | sed 's/ours=//;s/ retail=/\//')
    echo "$(basename $o) $sz $(echo "$d" | grep -c '^  \*') $s"
  done
done
