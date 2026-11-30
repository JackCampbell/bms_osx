#!/bin/bash
# views.sh <stage> <name> <map> <x y z> <pitch yaw>: cold, -mtl_noshippedshaders; 3000 frames into <map>, move to the view,
# switch expensive water on (its reflection and refraction views and their pipelines are new then), jpeg the first frame after it and ones 3, 10 and 60 frames later (-mtl_test_capture_asplayed: the
# shots show the frames as played).
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-required
R="python3 -I /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-metal-required/devtools/bytematch/bms/macos/metal/mtlrun.py"
st=$1; name=$2; map=$3; x=$4; y=$5; z=$6; p=$7; yw=$8; S=$L/$st
export BMS_STEAMSTUB=1
id=$(otool -s __TEXT __info_plist -v $S/bms_osx | grep -o "com\.crowbarcollective\.bmsmtl[a-z0-9]*" | head -1)
[ -n "$id" ] || { echo "no private id"; exit 1; }
rm -rf "$S/bms/mtlpipelines" "$S/bms/mtlpipelines.bin" "$S/bms/mtlshadercache" "$(getconf DARWIN_USER_CACHE_DIR)$id"
echo "== views $name $(date +%T) stage $st load $(sysctl -n vm.loadavg) games $(pgrep -x bms_osx | wc -l | tr -d ' ')" | tee -a $L/ev/log.txt
$R $S $L/ev/$name --map $map --frames 3000 --timeout 900 --cmds "god; notarget; noclip; ent_fire env_fade Kill; ent_fire point_viewcontrol Disable; cl_drawhud 0; r_drawviewmodel 0; r_cheapwaterstart 10000; r_cheapwaterend 20000; wait 120; setpos_exact $x $y $z; setang_exact $p $yw 0; wait 120; jpeg mtl_vpre 100; wait 10; r_waterforceexpensive 1; r_waterforcereflectentities 1; jpeg mtl_v0 100; wait 3; jpeg mtl_v1 100; wait 7; jpeg mtl_v2 100; wait 50; jpeg mtl_v3 100; wait 30" -- -metal -mtl_noshippedshaders -mtl_test_capture_asplayed -gl_trace_frames +mtl_hitch_ms 50 +mtl_pipeline_log_ms 20 | tee -a $L/ev/log.txt
