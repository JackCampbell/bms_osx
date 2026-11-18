#!/bin/bash
# Decompile retail stdshader_dx9.so functions with headless Ghidra (bms-cb-npc1's Ghidra 12.2 and
# its DecompList.java with the PIC thunk attached by address: ghidra/DecompThunk.java; project
# imported with -noanalysis under $G/proj).
# usage: ghdec.sh <out.c> 0xADDR [0xADDR ...]
# Env VARS="<header>:<struct>:<param>" names <param>[i] as that struct's int fields.
HERE=$(cd "$(dirname "$0")" && pwd)
GH=${GH:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/ghidra_12.2_PUBLIC}
G=${G:-/Volumes/Expansion/mac-ports/blackmesa-work/render/ghidra}
SO=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/stdshader_dx9.so
out=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); shift
[ -d "$G/proj/dx9.rep" ] || { mkdir -p "$G/proj"; cp "$SO" "$G/";
  JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk} "$GH/support/analyzeHeadless" "$G/proj" dx9 \
    -import "$G/stdshader_dx9.so" -noanalysis > "$G/import.log" 2>&1; }
mkdir -p "$G/scripts" && cp "$HERE/ghidra/DecompThunk.java" "$G/scripts/"
list=$(mktemp); printf '%s\n' "$@" > "$list"
JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk} "$GH/support/analyzeHeadless" "$G/proj" dx9 \
  -process stdshader_dx9.so -noanalysis -readOnly -scriptPath "$G/scripts" \
  -postScript DecompThunk.java "$list" "$out.raw" 0x4cceb > "$G/decomp.log" 2>&1 || tail -20 "$G/decomp.log"
rm -f "$list"
"$HERE/../../.venv-bms/bin/python" "$HERE/ghannot.py" "$SO" "$("$HERE/maps/merged.sh" stdshader_dx9)" "$out.raw" ${VARS:+--vars "$VARS"} > "$out"
