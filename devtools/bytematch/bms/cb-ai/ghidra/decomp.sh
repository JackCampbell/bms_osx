#!/bin/bash
# Decompile retail server_srv.so functions with headless Ghidra (project imported with -noanalysis).
# usage: decomp.sh <list file: "0xADDR name" per line> <out.c>
# From bms-cb-npc1's devtools/bytematch/bms/cb-npc1/ghidra/decomp.sh: Ghidra 12.2 with arm64 natives
# is npc1's install ($GHIDRA); the project is this lane's copy ($GH).
GHIDRA=${GHIDRA:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/ghidra_12.2_PUBLIC}
GH=${GH:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-ai/ghidra}
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$GH/scripts" && cp "$HERE/DecompList.java" "$GH/scripts/"
JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk} "$GHIDRA/support/analyzeHeadless" "$GH/proj" bms \
  -process server_srv.so -noanalysis -readOnly -scriptPath "$GH/scripts" \
  -postScript DecompList.java "$(cd "$(dirname "$1")" && pwd)/$(basename "$1")" "$(cd "$(dirname "$2")" && pwd)/$(basename "$2")" \
  > "$GH/decomp.log" 2>&1 || tail -20 "$GH/decomp.log"
"$HERE/../../../../.venv-bms/bin/python" "$HERE/annotate.py" "$2" > "$2.tmp" && mv "$2.tmp" "$2"
