#!/bin/bash
# The cold bm_c2a5a walk of lane bms-r11-metalcache (menu_probe.py --mode full: its four outdoor
# positions, 60 frames of +forward at each), run through mtlrun.py so it never takes focus, with
# per-frame present times (-gl_trace_frames; ToGL and tometal both print GL_PRESENT <time>).
#   walk.sh <stage> <out-dir> [extra launch args, e.g. -metal]
# Then: walkstats.py <out-dir>/stdout.log
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
stage=$1; out=$2; shift 2
coords=("1837.83 -3589.51 3712|20 0 0" "1810.78 -3582.26 3056|0 90 0" "1312 8000 1472|0 270 0" "10240 2032 -2386|0 180 0")
first=${coords[0]}
cmds="gameui_hide; noclip; ai_disable; notarget; god; ent_fire env_fade Kill; mat_vsync 0; fps_max 0"
cmds="$cmds; setpos_exact ${first%%|*}; setang ${first##*|}; wait 160; echo WALK_START; wait 40"
for c in "${coords[@]:1}" "$first"; do
  cmds="$cmds; setpos_exact ${c%%|*}; setang ${c##*|}; wait 100; +forward; wait 60; -forward; wait 30"
done
cmds="$cmds; echo WALK_END; wait 15"
exec python3 "$here/mtlrun.py" "$stage" "$out" --map bm_c2a5a --frames 120 --timeout 900 --cmds "$cmds" -- -gl_trace_frames "$@"
