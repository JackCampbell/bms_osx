#!/bin/bash
# Decompile every retail client.so function the client manifest puts at a link slot.
# usage: dectu.sh <link index> [name]   -> $G/dec/<name or link>.c
# Ghidra 12.2 (built by cb-npc1) with the client.so project in $G (imported with -noanalysis).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
G=${G:-/Volumes/Expansion/mac-ports/blackmesa-work/ccl-world-b}
GH=/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/ghidra_12.2_PUBLIC
PY="$HERE/../../../.venv-bms/bin/python"
N=${2:-$1}
mkdir -p "$G/dec" "$G/scripts"
cp "$HERE/DecompClient.java" "$G/scripts/"
python3 - "$1" "$HERE/../../manifest-client/client.manifest.json" > "$G/dec/$N.lst" <<'EOF'
import json, sys
d = json.load(open(sys.argv[2]))
for t in d['tus']:
    if int(t['link_index']) == int(sys.argv[1]):
        for f in t['functions']:
            print(f[0], f[1], f[2] or '')
EOF
JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk} "$GH/support/analyzeHeadless" "$G/proj" bmsclient \
  -process client.so -noanalysis -scriptPath "$G/scripts" \
  -postScript DecompClient.java "$G/dec/$N.lst" "$G/dec/$N.raw.c" > "$G/dec/$N.log" 2>&1 || tail -20 "$G/dec/$N.log"
"$PY" "$HERE/annotate.py" "$G/dec/$N.raw.c" > "$G/dec/$N.c"
grep -c "^// ====" "$G/dec/$N.c"
