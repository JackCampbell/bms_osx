#!/bin/bash
# nestscan.sh <listfile>: for each line "<tu basename> <mangled retail name>", find the method in the TU,
# generate nested-if variants (autonest.py) and score them (mrun.sh). Appends results to <listfile>.out.
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../../.." && pwd)
CXXFILT=/opt/homebrew/opt/llvm/bin/llvm-cxxfilt
while read -r tu mangled; do
  [ -z "$tu" ] && continue
  src=$(ls "$TREE"/game/server/bms/$tu.cpp)
  dem=$($CXXFILT "$mangled" | sed 's/(.*//')
  cls=${dem%::*}; cls=${cls##*::}; meth=${dem##*::}
  if grep -q "^[A-Za-z].*\b$cls::$meth(" "$src"; then m="$cls::$meth"; elif grep -q "^class $cls\\b" "$src"; then m="$cls/$meth"; else m="$meth"; fi
  v="$HERE/runs/nest_${tu}_${meth//[^A-Za-z0-9_]/_}.py"
  n=$(python3 "$HERE/autonest.py" "$src" "$m" "$v" 2>&1)
  echo "== $tu $m sites=$n"
  if [[ "$n" =~ ^[0-9]+$ ]] && [ "$n" -gt 0 ]; then
    "$HERE/mrun.sh" "$src" "$m" "$v" "$mangled" "$HERE/runs/nest_$tu"
  fi
done < "$1" | tee -a "$1.out"
