#!/bin/bash
# Strict-match single objects against retail engine.so (r3c map) as if they were <tu>.o, e.g. pvar.sh variants:
# tuscore.sh <tu> <obj> [<obj> ...]   -> per object: exact/total and the non-exact functions (LIST=1)
# SRV=1 matches against engine_srv.so (full symbols) instead.
set -euo pipefail
L=$(cd "$(dirname "$0")/../../../.." && pwd)
TU=$1; shift
PY=$L/devtools/bytematch/.venv-bms/bin/python
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
for o in "$@"; do
  D=$(mktemp -d /tmp/engr3_tus.XXXXXX)
  ln -s "$(cd "$(dirname "$o")" && pwd)/$(basename "$o")" "$D/$TU.o"
  if [ "${SRV:-0}" = 1 ]; then
    "$PY" "$L/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search --json "$D/r.json" "$R/engine_srv.so" "$D" > /dev/null
  else
    "$PY" "$L/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search \
      --retail-map "${MAP:-/Volumes/Storage/sco/bms-survey/symbols/out/26713286/engine.lnx.map.r3e}" \
      --json "$D/r.json" "$R/engine.so" "$D" > /dev/null
  fi
  "$PY" - "$D/r.json" "$o" "${LIST:-0}" <<'EOF'
import json, sys
d = json.load(open(sys.argv[1]))
ex = [f for f in d if f['status'] == 'exact']
named = [f for f in d if f['status'] != 'unnamed']
print(f"{sys.argv[2]}: exact {len(ex)} / named {len(named)} ({sum(f['size'] for f in ex)} B)")
if sys.argv[3] == '1':
    for f in named:
        if f['status'] != 'exact':
            print(f"   {f['status']:10s} {f.get('cls') or '':20s} {f['size']:6d} {f['name']}")
EOF
  rm -rf "$D"
done
