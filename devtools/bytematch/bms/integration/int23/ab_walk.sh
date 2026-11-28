#!/bin/bash
# Integration 23's walk on a machine shared with other work: int22 (A, <int23-dir>/ctl/game) and
# int23 (B, <int23-dir>/mac-game/game) interleaved, so both meet about the same load. Each run is
# lane bms-r9-menuwarm's menu stay, first bm_c2a5a load and cold walk (metalcache/menu_probe.py
# --mode full), with the shared content and shader files read into the file cache first.
#   usage: ab_walk.sh <int23-dir> [run ...]     (default: A1 B1 A2 B2 AW BW)
# A1 B1 A2 B2 start with no Metal cache (each its own private bundle identifier, none existing);
# AW and BW reuse the cache of A2 and of B2. load-<run>.tsv samples the machine every 5 s:
# 1-minute load, games (this run's included), Metal compiler CPU %, Roblox CPU %, GPU use %.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mc=$(cd "$here/../../macos/metalcache" && pwd)
L=$(cd "$1" && pwd); shift
runs=${*:-A1 B1 A2 B2 AW BW}
B=/Volumes/Expansion/mac-ports/blackmesa-work
E=$L/evidence/ab
CACHE=$(getconf DARWIN_USER_CACHE_DIR)
export PYTHONDONTWRITEBYTECODE=1 TMPDIR=$L/tmp
mkdir -p "$E" "$TMPDIR"
sample() {
  echo "$(sysctl -n vm.loadavg | awk '{print $2}') $(pgrep -f 'bms_osx -game' | wc -l | tr -d ' ')" \
    "$(ps -Ao %cpu=,comm= | awk '/MTLCompilerService/ {s+=$1} END {print int(s)}')" \
    "$(ps -Ao %cpu=,comm= | awk '/RobloxPlayer$/ {s+=$1} END {print int(s)}')" \
    "$(ioreg -r -d 1 -c IOAccelerator | grep -o '"Device Utilization %"=[0-9]*' | head -1 | cut -d= -f2)"
}
for run in $runs; do
  case $run in
    A1) letter=p keep=0 ;; B1) letter=q keep=0 ;; A2) letter=r keep=0 ;; B2) letter=s keep=0 ;;
    AW) letter=r keep=1 ;; BW) letter=s keep=1 ;;
    *) echo "unknown run $run"; exit 1 ;;
  esac
  src=$L/mac-game/game; [ "${run:0:1}" = A ] && src=$L/ctl/game
  id=com.crowbarcollective.i23walk0
  if [ $keep = 0 ]; then
    [ ! -e "$CACHE$id$letter" ] || { echo "$run: cache $id$letter already exists"; exit 1; }
  else
    [ -d "$CACHE$id$letter" ] || { echo "$run: no cache $id$letter from the cold run"; exit 1; }
  fi
  python3 "$mc/map_pages.py" read "$B/bms-r9-menuwarm/evidence/map-cache-ranges.json" > "$E/$run-map-cache-read.log"
  python3 "$mc/warm_shader_files.py" "$src" --read > "$E/$run-vcs-read.log"
  : > "$E/load-$run.tsv"
  ( while :; do sample >> "$E/load-$run.tsv"; /bin/sleep 5; done ) & watcher=$!
  echo "$(date '+%H:%M:%S') $run start: $(sample)"
  # menu_probe writes <root>/evidence/<label>; E's parent holds this script's results.
  python3 "$mc/menu_probe.py" "$L" "ab-$run" "$letter" --mode full --keep-cache --source "$src" --id-prefix "$id" \
    --limit 1200
  echo "$(date '+%H:%M:%S') $run end rc $?: $(sample)"
  kill $watcher; wait $watcher 2>/dev/null
  rm -rf "$E/$run"; mv "$L/evidence/ab-$run" "$E/$run"
  /bin/sleep 5
done
python3 "$here/walk_summary.py" "$E" $runs
