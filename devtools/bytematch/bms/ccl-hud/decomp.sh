#!/bin/bash
# Decompile retail client.so functions with headless Ghidra (project imported with -noanalysis,
# copied from the ccl-npc-weapons import) and annotate the output.
# usage: decomp.sh <link> [...]     -> $G/dec/<link>.c (every manifest function of the TU)
#        decomp.sh -l <list> <out.c>  ("0xADDR [name]" per line)
# Ghidra 12.2 (arm64 natives) from the cb-npc1 lane: $GH.
GH=${GH:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1}
G=${G:-/Volumes/Expansion/mac-ports/blackmesa-work/ccl-hud}
HERE=$(cd "$(dirname "$0")" && pwd)
PY="$HERE/../../.venv-bms/bin/python"
cp "$HERE/DecompListClient.java" "$G/scripts/"
run() {
  JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk} "$GH/ghidra_12.2_PUBLIC/support/analyzeHeadless" "$G/proj" client \
    -process client.so -noanalysis -readOnly -scriptPath "$G/scripts" \
    -postScript DecompListClient.java "$1" "$2" > "$G/decomp.log" 2>&1 || tail -20 "$G/decomp.log"
  "$PY" "$HERE/annotate_client.py" "$2" > "$2.tmp" && mv "$2.tmp" "$2"
}
if [ "$1" = "-l" ]; then
  run "$(cd "$(dirname "$2")" && pwd)/$(basename "$2")" "$(cd "$(dirname "$3")" && pwd)/$(basename "$3")"
  exit
fi
for l in "$@"; do
  python3 "$HERE/tus.py" "$l" | awk '/^  0x/ {print $1}' > "$G/dec/$l.lst"
  run "$G/dec/$l.lst" "$G/dec/$l.c"
  echo "$l: $(grep -c '^// ====' "$G/dec/$l.c") functions -> $G/dec/$l.c"
done
