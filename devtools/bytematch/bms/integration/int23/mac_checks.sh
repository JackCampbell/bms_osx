#!/bin/bash
# Integration 23's targeted Mac checks, one background game at a time (launch.sh, Steam app 480,
# or its offline Steam stand-in when no Steam client runs; Steam is never started here).
# Every test stage's executable gets a private bundle identifier com.crowbarcollective.i23*, so no
# run reads or writes the game's own Metal cache; `clean` deletes the private caches.
#   usage: mac_checks.sh <int23-dir> [static preload walk menugl gl trace regress compat clean]
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mc=$(cd "$here/../../macos/metalcache" && pwd)
L=$(cd "$1" && pwd); shift
steps=${*:-static preload walk menugl gl trace regress compat clean}
pgrep -x steam_osx >/dev/null && echo "Steam client running: real libsteam_api" \
  || echo "Steam client not running: runs use the offline libsteam_api stub"
export PYTHONDONTWRITEBYTECODE=1 TMPDIR=$L/tmp
F=$L/tools/frontpid E=$L/evidence NEW=$L/mac-game/game
B=/Volumes/Expansion/mac-ports/blackmesa-work
USERDATA=/Volumes/Storage/sco/bms-survey/evidence/user-play-1127
USERLIST=$USERDATA/glshaders.cfg
CACHE=$(getconf DARWIN_USER_CACHE_DIR)
mkdir -p "$E" "$TMPDIR"
# Machine load and other games or builds, noted next to every run.
load() {
  echo "load $(sysctl -n vm.loadavg) | other games: $(pgrep -x bms_osx | wc -l | tr -d ' ')" \
    "| containers: $(docker ps -q 2>/dev/null | wc -l | tr -d ' ') | busiest: $(ps -Ao %cpu=,comm= -r |
      head -4 | awk '{c=$1; $1=""; n=split($0,p,"/"); printf "%s %s%%; ", p[n], c}')"
}
preload() { # label [play-test copy with glshaders.cfg, save/ and cfg/]
  local stage=$L/s-$1 user=()
  rm -rf "$stage" "$E/$1"
  cp -c -R "$NEW" "$stage"
  rm -f "$stage/bms/glshaders.cfg"
  # With the play-test copy its saved video settings come too: on a stage without them the engine
  # auto-configures and then disregards the user list.
  if [ -n "${2:-}" ]; then
    cat "$2/glshaders.cfg" > "$stage/bms/glshaders.cfg"
    user=(--user "$2")
  fi
  python3 "$here/lanecheck.py" "$NEW" "$stage" "$E/$1" "$here/preload.cfg" --frontpid "$F" --timeout 400 \
    ${user[@]+"${user[@]}"} -- -gl_trace_shader_links -preloadglshaders +wait 100 +quit | cut -c1-400
  grep -a -o -E "(Loaded|Could not load) program cache file.*|Precache: Took.*|.*shader cache will be disregarded" \
    "$E/$1/stdout.log" | cut -c1-200
  echo "replay draws: $(grep -ac '^GL_PRELOAD_DRAW ' "$E/$1/stdout.log"), failed:" \
    "$(grep -a '^GL_PRELOAD_DRAW ' "$E/$1/stdout.log" | awk '$3 != 1' | wc -l | tr -d ' ')"
  echo "warning lines: $(grep -a -c -E "Couldn't load combo|Could not link|Invalid shader linkage|was negative|m_pHardwareShaders was null|out-of-date shader cache|shader cache will be disregarded|preload failed" "$E/$1/stdout.log")"
  grep -a -E "Couldn't load combo|Could not link|Invalid shader linkage|preload failed" "$E/$1/stdout.log" | cut -c1-200 | head
  # The game writes the user list back on quit.
  [ -f "$stage/bms/glshaders.cfg" ] && cp "$stage/bms/glshaders.cfg" "$E/$1/glshaders-after.cfg"
}
for s in $steps; do
  echo "== $s"; load
  case $s in
    static)
      python3 "$here/stagecheck.py" "$NEW" "$TMPDIR/static" "$USERLIST" ;;
    preload)
      preload preload-factory
      preload preload-userold "$USERDATA"
      python3 "$here/stagecheck.py" "$NEW" "$TMPDIR/static" "$E/preload-userold/glshaders-after.cfg" ;;
    walk)  # first bm_c2a5a load and cold walk: private Metal cache empty, then the same cache warm
      id=com.crowbarcollective.i23walk0
      letter=${WALK_LETTER:-a}  # a new letter per series: the first run must find no cache
      # WALK_REUSE=1 runs on the cache an earlier series with this letter left.
      [ "${WALK_REUSE:-0}" = 1 ] || [ ! -e "$CACHE$id$letter" ] || { echo "cache $id$letter already exists"; exit 1; }
      for label in ${WALK_RUNS:-cold warm}; do
        python3 "$mc/map_pages.py" read "$B/bms-r9-menuwarm/evidence/map-cache-ranges.json" \
          > "$E/$label-map-cache-read.log"
        python3 "$mc/warm_shader_files.py" "$NEW" --read > "$E/$label-vcs-read.log"
        load
        python3 "$mc/menu_probe.py" "$L" "$label" "$letter" --mode full --keep-cache --source "$NEW" --id-prefix "$id"
        load
        /bin/sleep 15
      done
      python3 "$here/walk_summary.py" "$E" ${WALK_RUNS:-cold warm} ;;
    menugl)  # 30 s or more on the menu while the warm-up runs, then a map, with every GL call checked
      # (2700 `wait`s took only 12-22 s of menu; the timestamps in console.log give the real time)
      python3 "$here/gltrace.py" "$L" menu-c2a5a "$NEW" bm_c2a5a --menu-ticks 9000 --flag=-gl_trace_bgcompile ;;
    gl)
      python3 "$here/gltrace.py" "$L" c1a0a "$NEW" bm_c1a0a
      load
      python3 "$here/gltrace.py" "$L" c4a3a "$NEW" bm_c4a3a ;;
    trace)  # control: with the switch the same map prints the lines every other run must not have
      python3 "$here/lanecheck.py" "$NEW" "$L/s-trace" "$E/trace-on" "$here/trace.cfg" --frontpid "$F" \
        --timeout 400 -- -gl_trace_draw_states +map bm_c1a0a | cut -c1-400
      for d in "$E"/*/; do
        d=${d%/}; [ -f "$d/stdout.log" ] || continue
        echo "$(basename "$d"): GL_DRAW_STATE lines $(grep -ac 'GL_DRAW_STATE' "$d/stdout.log")," \
          "switch on the command line $(grep -c -- '-gl_trace_draw_states' "$d/command.json" 2>/dev/null)"
      done ;;
    regress)
      python3 "$here/probe.py" "$L" saveload quit-menu ;;
    compat)
      python3 -c "import sys; sys.path.insert(0, '$here'); import probe; from pathlib import Path; probe.make_stage(Path('$NEW'), Path('$L/s-compat'))"
      "$F" 900 > "$E/compat-front.log" 2>&1 & fw=$!
      "$here/compat_attach.sh" "$L/s-compat" "$E/compat-mac"
      rc=$?; kill $fw 2>/dev/null; (exit $rc) ;;
    clean)
      ls -d "$CACHE"com.crowbarcollective.i23* 2>/dev/null
      rm -rf "$CACHE"com.crowbarcollective.i23*
      rm -rf "$L"/s-* "$L"/stage-* "$L"/gltrace "$L"/menu "$L"/tmp
      echo "left: $(ls -d "$CACHE"com.crowbarcollective.i23* 2>/dev/null | wc -l | tr -d ' ') private caches" ;;
    *) echo "unknown step $s"; exit 1 ;;
  esac
  echo "== $s rc $?"; load
done
