#!/bin/bash
# Step 1 of lane bms-r11-metalcache: the integration 20 menu stay, first bm_c2a5a load and cold walk,
# run back to back with one private bundle identifier, so run 1 starts with no Apple Metal cache and
# the later runs reuse the cache the earlier ones wrote. Every run has an empty user shader list
# (glshaders.cfg), so only the Metal cache differs. Before each, the content pages a finished
# bm_c2a5a load keeps resident and the warm-up list's shader files are read (as in integration 20).
#   usage: runs.sh <cache-letter> <label> [<label> ...] [-- extra menu_probe.py arguments]
# The first label must find no cache for the letter (it is created); later labels keep it.
# LANE_DIR (results) and SRC (the game folder to clone) override the defaults.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
R=${LANE_DIR:-$B/bms-r11-metalcache}
SRC=${SRC:-$B/int21/mac-game/game}
letter=$1; shift
labels=()
while [ $# -gt 0 ] && [ "$1" != -- ]; do labels+=("$1"); shift; done
[ "${1:-}" = -- ] && shift
export PYTHONDONTWRITEBYTECODE=1 TMPDIR=$R/tmp
mkdir -p "$R/evidence" "$TMPDIR"
rc=0
for label in "${labels[@]}"; do
  python3 "$here/map_pages.py" read "$B/bms-r9-menuwarm/evidence/map-cache-ranges.json" > "$R/evidence/$label-map-cache-read.log"
  python3 "$here/warm_shader_files.py" "$SRC" --read > "$R/evidence/$label-vcs-read.log"
  python3 "$here/menu_probe.py" "$R" "$label" "$letter" --mode full --keep-cache --source "$SRC" "$@" || rc=1
  /bin/sleep 15
done
exit $rc
