#!/bin/bash
# Decompile retail engine_srv.so functions with headless Ghidra (bms-cb-npc1's Ghidra 12.2 build and
# DecompList.java/annotate.py, project imported once with -noanalysis under $W).
# usage: decomp.sh <list file: "0xADDR name" per line> <out.c>
GH=${GH:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/ghidra_12.2_PUBLIC}
W=${W:-/Volumes/Expansion/mac-ports/blackmesa-work/engine-r3/ghidra}
BIN=${BIN:-/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/engine_srv.so}
HERE=$(cd "$(dirname "$0")" && pwd)
export JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk}
mkdir -p "$W/scripts" "$W/proj" && cp "$HERE/DecompList.java" "$W/scripts/"
NAME=$(basename "$BIN")
if [ ! -d "$W/proj/engine.rep" ]; then
  "$GH/support/analyzeHeadless" "$W/proj" engine -import "$BIN" -noanalysis > "$W/import.log" 2>&1 || { tail -20 "$W/import.log"; exit 1; }
fi
"$GH/support/analyzeHeadless" "$W/proj" engine -process "$NAME" -noanalysis -readOnly -scriptPath "$W/scripts" \
  -postScript DecompList.java "$(cd "$(dirname "$1")" && pwd)/$(basename "$1")" "$(cd "$(dirname "$2")" && pwd)/$(basename "$2")" \
  > "$W/decomp.log" 2>&1 || tail -20 "$W/decomp.log"
RETAIL=$BIN "$HERE/../../../.venv-bms/bin/python" "$HERE/annotate.py" "$2" > "$2.tmp" && mv "$2.tmp" "$2"
