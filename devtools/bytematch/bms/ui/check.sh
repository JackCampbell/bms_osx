#!/bin/bash
# Match one object against a stripped retail module and list functions matching a regex.
# usage: check.sh <module> <obj.o> [name-regex]     e.g. check.sh GameUI vgui2/vgui_controls/obj_o4/Panel.o Sizer
HERE=$(cd "$(dirname "$0")" && pwd)
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286
MAP=$M/$1.lnx.map${MAPEXT-.r3f}; [ -f "$MAP" ] || MAP=$M/$1.lnx.map.r3e; [ -f "$MAP" ] || MAP=$M/$1.lnx.map.r3d; [ -f "$MAP" ] || MAP=$M/$1.lnx.map.r3c; [ -f "$MAP" ] || MAP=$M/$1.lnx.map.r3b; [ -f "$MAP" ] || MAP=$M/$1.lnx.map.r3
"$HERE/../../.venv-bms/bin/python" "$HERE/fnmatch_named.py" --quiet --retail-map "$MAP" \
  --json /tmp/check_$$.json "$R/$1.so" "$2" | head -1
"$HERE/../../.venv-bms/bin/python" - "$3" /tmp/check_$$.json <<'EOF'
import json, re, sys
pat = re.compile(sys.argv[1] or '.')
for r in json.load(open(sys.argv[2])):
    if pat.search(r['name']):
        print(('ok  ' if r['found'] else 'MISS'), r['size'], r['name'], r.get('found_at') or '')
EOF
rm -f /tmp/check_$$.json
