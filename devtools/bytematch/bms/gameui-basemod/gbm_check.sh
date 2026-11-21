#!/bin/bash
# Strict per-object check with the round-3f GameUI name map: match one object against retail
# GameUI.so using strict_exact() and list functions matching a regex.
# usage: gbm_check.sh <obj.o> [name-regex]
HERE=$(cd "$(dirname "$0")" && pwd)
PY=$HERE/../../.venv-bms/bin/python
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/GameUI.so
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/GameUI.lnx.map.r3g
J=$(mktemp)
"$PY" "$HERE/gbm_fnmatch.py" --quiet ${FNFLAGS:-} --retail-map "$M" --json "$J" "$R" "$1" | head -2
"$PY" - "${2:-}" "$J" <<'EOF'
import json, re, sys
pat = re.compile(sys.argv[1] or '.')
for r in json.load(open(sys.argv[2])):
    if pat.search(r['name']):
        tag = 'ok  ' if r['status'] == 'exact' else ('fnd ' if r['found'] else 'MISS')
        extra = r['cls'] or ''
        print(tag, f"{r['size']:5d}", r['name'], r.get('retail') or r.get('found_at') or '', extra)
EOF
rm -f "$J"
