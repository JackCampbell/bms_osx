#!/bin/bash
# M7 renderer-switch checks on stage s4 (private bundle ID), all through mtlrun.py (nofocus launcher).
set -u
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal
W=/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-metal
R="python3 $W/devtools/bytematch/bms/macos/metal/mtlrun.py"
S=${S:-$L/s4}
T=$L/m7/t
run() { name=$1; cmds=$2; shift 2; rm -rf "$T/$name"; $R "$S" "$T/$name" --frames 400 --cmds "$cmds" --timeout 300 -- "$@" > "$T/$name.log" 2>&1
  echo "== $name: $(tail -1 "$T/$name.log")"
  grep -h "^Renderer\|Renderer set to\|Renderer:\|\[tometal\] device\|GL_RENDERER\|Could not save" "$T/$name/stdout.log" | sort -u | sed 's/^/   /'
  echo "   saved: $(head -1 "$S/bms/cfg/renderer_mac.cfg" 2>/dev/null || echo none); pending: $( [ -e "$S/bms/cfg/renderer_mac.pending" ] && echo yes || echo no)"
  cmp -s "$S/bms/cfg/videoconfig_mac.cfg" "$T/videoconfig_before.cfg" && echo "   videoconfig_mac.cfg unchanged" || { echo "   videoconfig_mac.cfg CHANGED:"; diff "$T/videoconfig_before.cfg" "$S/bms/cfg/videoconfig_mac.cfg" | sed 's/^/     /'; }
  cmp -s "$S/bms/glshaders.cfg" "$T/glshaders_before.cfg" && echo "   glshaders.cfg unchanged" || echo "   glshaders.cfg changed ($(wc -c < "$S/bms/glshaders.cfg") bytes)"
}
rm -f "$S/bms/cfg/renderer_mac.cfg" "$S/bms/cfg/renderer_mac.pending"
run t1-default "mat_renderer_mac 1"                 # no setting: OpenGL; then choose Metal from the console
run t2-saved-metal "mat_renderer_mac 0"             # saved Metal; then choose OpenGL
run t3-saved-gl ""                                  # saved OpenGL
run t4-flag-metal "" -metal                         # -metal over saved OpenGL
printf 'renderer metal\n' > "$S/bms/cfg/renderer_mac.cfg"
run t5-flag-gl "" -gl                               # -gl over saved Metal
: > "$S/bms/cfg/renderer_mac.pending"
run t6-pending ""                                   # a Metal start that never finished: OpenGL, saved reset
