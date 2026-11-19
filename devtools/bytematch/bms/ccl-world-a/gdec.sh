#!/bin/bash
# Ghidra decompilation of every retail client.so function of lane TUs (manifest order), one
# Ghidra session for all links given.
# usage: gdec.sh <link|0xaddr> [...]   -> $WORK/dec/<link>.c (addresses: $WORK/dec/addrs.c)
# Project: $WORK/proj (client.so imported with -noanalysis; see the lane report).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
WORK=${GHIDRA_WORK:-/Volumes/Expansion/mac-ports/blackmesa-work/ccl-world-a}
GH=${GHIDRA_HOME:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/ghidra_12.2_PUBLIC}
export JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk/libexec/openjdk.jdk/Contents/Home}
PY=$TREE/devtools/bytematch/.venv-bms/bin/python
OUT=$WORK/dec; mkdir -p "$OUT"
ADDRS=$(mktemp /tmp/gdec.XXXX)
for L in "$@"; do
  case $L in
    0x*) echo "$L addrs" ;;
    *) "$PY" "$HERE/lane.py" fns "$L" | awk -v l="$L" '/^  0x/{print $1, l}' ;;
  esac
done > "$ADDRS"
RAW=$OUT/session.raw.c
"$GH/support/analyzeHeadless" "$WORK/proj" ccl -process client.so -noanalysis -readOnly \
  -scriptPath "$HERE/ghidra" -postScript DecompClient.java "$ADDRS" "$RAW" > "$OUT/session.ghidra.log" 2>&1 \
  || { tail -20 "$OUT/session.ghidra.log"; exit 1; }
rm -f "$ADDRS"
"$PY" "$HERE/ghidra/annotate_client.py" "$RAW" > "$RAW.ann"
python3 - "$RAW.ann" "$OUT" <<'EOF'
import re, sys, collections
parts = collections.defaultdict(list); cur = None
for line in open(sys.argv[1]):
    m = re.match(r'// ==== (0x[0-9a-f]+) (\S+)', line)
    if m:
        cur = m.group(2)
    if cur:
        parts[cur].append(line)
for k, v in parts.items():
    open(f'{sys.argv[2]}/{k}.c', 'w').writelines(v)
    print(f"{sys.argv[2]}/{k}.c: {sum(1 for l in v if l.startswith('// ===='))} functions")
EOF
