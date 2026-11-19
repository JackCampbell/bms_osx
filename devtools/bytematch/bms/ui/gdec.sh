#!/bin/bash
# Decompile every retail function of a UI module that starts in [start, end) with headless Ghidra and
# annotate the output (gannot.py). The module must be imported into the lane's Ghidra project
# first (analyzeHeadless $W/proj <project> -import <module>.so).
# usage: gdec.sh <module> <project> <start> <end> <out.c>      e.g. gdec.sh GameUI gameui 0x27b680 0x27cee0 audio.c
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
G=${GHIDRA:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/ghidra_12.2_PUBLIC}
W=${W:-/Volumes/Expansion/mac-ports/blackmesa-work/ui-r2/ghidra}
MOD=$1; PROJ=$2; S=$3; E=$4; OUT=$5
LST=$(mktemp "$W/lst.XXXXXX")
python3 - "$MOD" "$S" "$E" > "$LST" <<'EOF'
import csv, sys
mod, s, e = sys.argv[1], int(sys.argv[2], 0), int(sys.argv[3], 0)
for r in csv.DictReader(open(f'/Volumes/Storage/sco/bms-survey/symbols/out/26713286/{mod}.lnx.csv')):
    a = int(r['address'], 16)
    if s <= a < e:
        print(hex(a), r['demangled'])
EOF
"$G/support/analyzeHeadless" "$W/proj" "$PROJ" -process "$MOD.so" -noanalysis -scriptPath "$W/scripts" \
  -postScript DecompList.java "$LST" "$OUT.raw" > "$OUT.log" 2>&1
"$HERE/../../.venv-bms/bin/python" "$HERE/gannot.py" "$MOD" "$OUT.raw" > "$OUT"
rm -f "$LST" "$OUT.raw"
grep -c '^// ====' "$OUT"
