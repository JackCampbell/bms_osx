#!/bin/bash
# Ghidra decompilation of every retail client.so function of lane TUs (manifest order).
# usage: gdec.sh <link> [...]   -> /Volumes/Expansion/mac-ports/blackmesa-work/ccl-world-a/dec/<link>.c
# Project: $WORK/proj (client.so imported with -noanalysis; see the lane report).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
WORK=${GHIDRA_WORK:-/Volumes/Expansion/mac-ports/blackmesa-work/ccl-world-a}
GH=${GHIDRA_HOME:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/ghidra_12.2_PUBLIC}
export JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk/libexec/openjdk.jdk/Contents/Home}
PY=$TREE/devtools/bytematch/.venv-bms/bin/python
OUT=$WORK/dec; mkdir -p "$OUT"
for L in "$@"; do
  ADDRS=$(mktemp /tmp/gdec.XXXX)
  "$PY" "$HERE/lane.py" fns "$L" | awk '/^  0x/{print $1, $4}' > "$ADDRS"
  "$GH/support/analyzeHeadless" "$WORK/proj" ccl -process client.so -noanalysis -readOnly \
    -scriptPath "$HERE/ghidra" -postScript DecompClient.java "$ADDRS" "$OUT/$L.raw.c" > "$OUT/$L.ghidra.log" 2>&1 \
    || { tail -20 "$OUT/$L.ghidra.log"; exit 1; }
  rm -f "$ADDRS"
  "$PY" "$HERE/ghidra/annotate_client.py" "$OUT/$L.raw.c" > "$OUT/$L.c"
  echo "$OUT/$L.c: $(grep -c '^// ====' "$OUT/$L.c") functions"
done
