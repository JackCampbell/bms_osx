#!/bin/bash
# Decompile retail client.so functions with headless Ghidra (project imported with -noanalysis).
# usage: dec.sh <out.c> 0xADDR [...]        or   dec.sh --tu <link index> <out.c>
# Ghidra 12.2 with arm64 natives (cb-npc1 lane build); project in $G/proj.
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
GH=/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/ghidra_12.2_PUBLIC
G=/Volumes/Expansion/mac-ports/blackmesa-work/ccl-shared
PY="$TREE/devtools/bytematch/.venv-bms/bin/python"
if [ "$1" = --tu ]; then
  OUT=$3; LST="$OUT.lst"
  python3 -c "
import json,sys
m=json.load(open('$TREE/devtools/bytematch/bms/manifest-client/client.manifest.json'))
for t in m['tus']:
    if t['link_index']==$2:
        for f in t['functions']: print(f[0])
" > "$LST"
else
  OUT=$1; shift; LST="$OUT.lst"; printf '%s\n' "$@" > "$LST"
fi
OUT=$(cd "$(dirname "$OUT")" && pwd)/$(basename "$OUT"); LST="$OUT.lst"
JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk} "$GH/support/analyzeHeadless" "$G/proj" client \
  -process client.so -noanalysis -readOnly -scriptPath "$G/scripts" \
  -postScript DecompList.java "$LST" "$OUT" > "$G/decomp.log" 2>&1 || tail -20 "$G/decomp.log"
"$PY" "$HERE/../ccl-npc-weapons/annotate.py" "$OUT" > "$OUT.tmp" && mv "$OUT.tmp" "$OUT"
rm -f "$LST"
