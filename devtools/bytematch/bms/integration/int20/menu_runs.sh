#!/bin/bash
# Integration 20 menu, first map load and cold walk runs, one after another. Before each, the
# content pages a finished bm_c2a5a load keeps resident (lane bms-r9-menuwarm's list) and the
# warm-up list's shader files are read, so the depot comes from the file cache. "Cold walk" refers
# to the shader caches: every run has an empty user list and a new Apple Metal cache.
#   usage: menu_runs.sh <label:cache-letter> ...
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
R=$B/int20
export PYTHONDONTWRITEBYTECODE=1 TMPDIR=$R/tmp
mkdir -p "$R/evidence" "$TMPDIR"
rc=0
for item in "$@"; do
  label=${item%:*} letter=${item#*:}
  python3 "$here/map_pages.py" read "$B/bms-r9-menuwarm/evidence/map-cache-ranges.json" > "$R/evidence/$label-map-cache-read.log"
  python3 "$here/warm_shader_files.py" "$R/mac-game/game" --read > "$R/evidence/$label-vcs-read.log"
  python3 "$here/menu_probe.py" "$R" "$label" "$letter" --mode full || rc=1
  /bin/sleep 15
done
exit $rc
