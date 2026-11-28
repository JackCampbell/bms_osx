#!/bin/bash
# Integration 22's targeted Mac checks, one background game at a time (launch.sh, Steam app 480).
# The client needs a running Steam client. ctl = <int22-dir>/ctl/game, int21's build staged again
# (control runs, so that a clean result shows the scenario can still fail).
#   usage: mac_checks.sh <int22-dir> [preload vort hud gl regress compat mp]     (default: all)
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
L=$(cd "$1" && pwd); shift
steps=${*:-preload vort hud gl regress compat mp}
pgrep -x steam_osx >/dev/null || { echo "the Steam client is not running"; exit 2; }
export PYTHONDONTWRITEBYTECODE=1 TMPDIR=$L/tmp
F=$L/tools/frontpid E=$L/evidence NEW=$L/mac-game/game CTL=$L/ctl/game
USERDATA=/Volumes/Storage/sco/bms-survey/evidence/user-play-1127
mkdir -p "$E" "$TMPDIR"
for s in $steps; do
  echo "== $s"
  case $s in
    preload)
      python3 "$here/lanecheck.py" "$NEW" "$L/s-pre" "$E/preload" "$here/preload.cfg" --frontpid "$F" --timeout 200 \
        -- -preloadglshaders +wait 100 +quit
      grep -a -E "Couldn't load combo|Loaded program cache|Could not link" "$E/preload/stdout.log" | cut -c1-200 ;;
    vort)
      for t in int22 ctl; do
        src=$NEW; [ $t = ctl ] && src=$CTL
        python3 "$here/lanecheck.py" "$src" "$L/s-vort-$t" "$E/vort-$t" "$here/vortslam.cfg" --frontpid "$F" \
          --user "$USERDATA" --timeout 400 -- +load autosave
      done ;;
    hud)
      python3 "$here/hud_cfg.py" "$E/hud.cfg" --setup 'mat_colorcorrection 0' --setup 'mat_software_aa_strength 0'
      for t in int22 ctl; do
        src=$NEW; [ $t = ctl ] && src=$CTL
        python3 "$here/lanecheck.py" "$src" "$L/s-hud-$t" "$E/hud-$t" "$E/hud.cfg" --frontpid "$F" \
          --user "$USERDATA" --timeout 400 -- +mat_hdr_level 2 +mat_hidpi 1 +map bm_c1a1a
      done
      (cd "$E" && python3 "$here/hud_halo.py" hud-int22/*.tga hud-ctl/*.tga) ;;
    gl)
      python3 "$here/gltrace.py" "$L" c1a0a "$NEW" bm_c1a0a
      python3 "$here/gltrace.py" "$L" c4a3a "$NEW" bm_c4a3a ;;
    regress)
      python3 "$here/probe.py" "$L" saveload trans-c4a3b quit-menu ;;
    compat)
      python3 -c "import sys; sys.path.insert(0, '$here'); import probe; from pathlib import Path; probe.make_stage(Path('$NEW'), Path('$L/s-compat'))"
      "$F" 900 > "$E/compat-front.log" 2>&1 & fw=$!
      "$here/compat_attach.sh" "$L/s-compat" "$L/compat-mac"
      kill $fw 2>/dev/null ;;
    mp)
      for t in int22 ctl; do
        src=$NEW; [ $t = ctl ] && src=$CTL
        python3 "$here/mpcheck.py" "$src" "$L/s-mp-$t" "$E/mp-$t" --frontpid "$F"
      done ;;
    *) echo "unknown step $s"; exit 1 ;;
  esac
  echo "== $s rc $?"
done
