#!/bin/bash
# querytest.sh <stage> <name> <map> [setpos/setang cmds]: warm map, then occlusion-query draws left out for 90 frames
# (mtl_test_skip_queries): r_pixelvisibility_spew around it, jpegs before and 45 frames into it (frames as played).
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-required
R="python3 -I /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-metal-required/devtools/bytematch/bms/macos/metal/mtlrun.py"
st=$1; name=$2; map=$3; pos=${4:-}; S=$L/$st
export BMS_STEAMSTUB=1
echo "== query $name $(date +%T) stage $st load $(sysctl -n vm.loadavg) games $(pgrep -x bms_osx | wc -l | tr -d ' ')" | tee -a $L/ev/log.txt
$R $S $L/ev/$name --map $map --frames 3000 --timeout 900 --cmds "god; notarget; cl_drawhud 0; $pos wait 120; jpeg mtl_q0 100; wait 10; developer 1; r_pixelvisibility_spew 1; wait 20; echo RQ_SKIP_START; mtl_test_skip_queries 90; wait 45; jpeg mtl_q1 100; wait 60; echo RQ_SKIP_END; wait 30; r_pixelvisibility_spew 0; developer 0; jpeg mtl_q2 100; wait 30" -- -metal -mtl_test_capture_asplayed +mtl_hitch_ms 50 | tee -a $L/ev/log.txt
