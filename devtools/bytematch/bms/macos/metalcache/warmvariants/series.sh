#!/bin/bash
# Lane bms-r11-warmvariants measurement series. usage: series.sh <label>:<letter>:<before|after>:<mode>[:keep[:flag]] ...
set -uo pipefail
B=/Volumes/Expansion/mac-ports/blackmesa-work; L=$B/bms-r11-warmvariants
M=$B/worktrees/bms-r11-warmvariants/devtools/bytematch/bms/macos/metalcache
export PYTHONDONTWRITEBYTECODE=1 TMPDIR=$L/tmp MTLSPY_DYLIB=$L/bin/libmtlspy.dylib
cd $M
for spec in "$@"; do
  IFS=: read -r label letter which mode keep flag <<< "$spec"
  src=$B/int22/mac-game/game; [ "$which" = after ] && src=$L/stage/game
  python3 map_pages.py read $B/bms-r9-menuwarm/evidence/map-cache-ranges.json > $L/evidence/$label-map-cache-read.log
  python3 warm_shader_files.py $src --read > $L/evidence/$label-vcs-read.log
  extra=(); [ -n "${keep:-}" ] && extra=(--keep-cache); [ -n "${flag:-}" ] && extra+=(--flag=$flag)
  python3 menu_probe.py $L $label $letter --mode $mode --source $src --id-prefix com.crowbarcollective.r11wvars \
    --launch $M/launch-spy.sh ${extra[@]+"${extra[@]}"}
  /bin/sleep 15
done
