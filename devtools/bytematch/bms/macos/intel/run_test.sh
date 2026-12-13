#!/bin/bash
# Intel test kit: build a private stage from a local Black Mesa install and run the short background test
# (menu with -metal, bm_c1a0a save/load, one level transition, quit). Muted, windowed, offline Steam stub, app 480.
# usage: run_test.sh <Black Mesa folder> [scenarios...]   results: <kit>/evidence/
KIT="$(cd "$(dirname "$0")" && pwd)"
content=$1; shift
[ -f "$content/bms/gameinfo.txt" ] || { echo "usage: $0 <Black Mesa folder> [scenarios]" >&2; exit 2; }
[ -d "$KIT/stage" ] || python3 "$KIT/make_stage.py" "$content" "$KIT/stage" || exit 1
export INTEL_LANE="$KIT" INTEL_LAUNCH="$KIT/tools/launch.sh" INTEL_FRONTWATCH="$KIT/tools/frontwatch"
{ sw_vers; uname -m; system_profiler SPDisplaysDataType; } > "$KIT/machine.txt" 2>&1
python3 -u "$KIT/tools/intel_probe.py" x86_64 "$KIT/stage" ${@:-menu-metal saveload transition}
