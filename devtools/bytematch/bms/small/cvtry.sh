#!/bin/bash
# One convar.cpp trial: compile <alt source> like build variant $VAR's tier1 (_srv), then print the
# non-exact functions against retail scenefilecache_srv.so and the .text order around the
# ipa-split group (ChangeStringValue .. ~ConVar).
# usage: cvtry.sh <tag> [alt convar.cpp] [-- extra gcc flags]
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
VAR=${VAR:-small5a}
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/scenefilecache_srv.so
T=$1; shift
D=$SRC/obj_logs/cv
"$HERE/tutry.sh" "$SRC/obj_bms/$VAR/logs/tier1__tier1_linux32_srv.log" tier1/convar.cpp "$D/$T.o" "$@" > "$D/$T.nm"
"$SRC/devtools/bytematch/.venv-bms/bin/python" "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" \
  --quiet --no-search --json "$D/$T.json" "$R" "$D/$T.o" | head -1
python3 - "$D/$T.json" <<'EOF'
import json, sys
for x in json.load(open(sys.argv[1])):
    if x['status'] != 'exact':
        print('  miss', x['name'], x['status'], x['size'])
EOF
/opt/homebrew/opt/llvm/bin/llvm-cxxfilt < "$D/$T.nm" | awk '/ChangeStringValue/{p=1} p{print "  " $3, $4} /~ConVar/{if(p) exit}' | cut -c1-60 | paste -sd'|' -
