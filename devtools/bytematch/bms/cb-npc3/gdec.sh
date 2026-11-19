#!/bin/bash
# Ghidra decompilation of every retail function of a TU (manifest order).
# usage: gdec.sh <tu-basename> [name-regex]   -> obj_logs/npc3/retail/<tu>.c
# Needs the analyzed project from ghidra/README.md (GHIDRA_WORK, default below).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
WORK=${GHIDRA_WORK:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc3}
GH=${GHIDRA_HOME:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc2/ghidra_12.2_PUBLIC}
export JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk/libexec/openjdk.jdk/Contents/Home}
TU=${1%.cpp}; RX=${2:-.}
OUT=$TREE/obj_logs/npc3/retail; mkdir -p "$OUT"
ADDRS=$(mktemp /tmp/gdec.XXXX)
python3 - "$TREE/devtools/bytematch/bms/manifest-server/server.manifest.json" "$TU.cpp" "$RX" > "$ADDRS" <<'EOF'
import json, re, sys
d = json.load(open(sys.argv[1])); ff = d['function_fields']; rx = re.compile(sys.argv[3])
t = next(t for t in d['tus'] if t['basename'] == sys.argv[2] or t['file'].endswith('/' + sys.argv[2]))
for f in t['functions']:
    f = dict(zip(ff, f))
    if f['kind'] != 'startup' and rx.search(f['dem'] or f['name']):
        print(hex(f['srv']), f['dem'])
EOF
"$GH/support/analyzeHeadless" "$WORK/proj" bms -process server_srv.so -noanalysis \
  -scriptPath "$HERE/ghidra" -postScript DecompAddrs.java "$ADDRS" "$OUT/$TU.c" > "$OUT/$TU.ghidra.log" 2>&1 \
  || { tail -20 "$OUT/$TU.ghidra.log"; exit 1; }
rm -f "$ADDRS"
PY=${PY:-$TREE/devtools/bytematch/.venv-bms/bin/python}
[ -x "$PY" ] || PY=/Users/yashsingh/.t3/worktrees/source-engine/t3-41e39ccd-5d351e312cfae4a8/devtools/bytematch/.venv-bms/bin/python
"$PY" "$HERE/gsym.py" "$OUT/$TU.c"
echo "$OUT/$TU.c: $(grep -c '^// ====' "$OUT/$TU.c") functions"
