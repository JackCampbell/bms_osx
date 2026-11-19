#!/bin/bash
# ui/check.sh with the round-3 GameUI name map: match one object against retail GameUI.so and list
# functions matching a regex (found = byte-exact anywhere).
# usage: gbm_check.sh <obj.o> [name-regex]
HERE=$(cd "$(dirname "$0")" && pwd)
PY=$HERE/../../../.venv-bms/bin/python
UI=$HERE/../ui
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/GameUI.so
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/GameUI.lnx.map.r3
J=$(mktemp)
"$PY" "$UI/fnmatch_named.py" --quiet --retail-map "$M" --json "$J" "$R" "$1" | head -1
"$PY" - "${2:-}" "$J" <<'EOF'
import json, re, sys
pat = re.compile(sys.argv[1] or '.')
for r in json.load(open(sys.argv[2])):
    if pat.search(r['name']):
        print(('ok  ' if r['found'] else 'MISS'), r['size'], r['name'], r.get('found_at') or '')
EOF
rm -f "$J"
