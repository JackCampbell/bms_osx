#!/bin/bash
# run.sh <stage> <name> <map> [gamedir] [extra launch args...]: one cold map run (stutterwalk STUT_MAP mode) on a private
# stage, -metal -mtl_noshippedshaders (every shader and pipeline compiled in this session), evidence in ev/<name>.
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-required
W=/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-metal-required/devtools/bytematch/bms/macos/metal
st=$1; S=$L/$1; name=$2; map=$3; gd=${4:-bms}; shift 4 2>/dev/null || shift $#
export BMS_STEAMSTUB=1 STUT_MAP=$map STUT_MAPWALK=${STUT_MAPWALK:-40} STUT_GAMEDIR=$gd PYTHONDONTWRITEBYTECODE=1
echo "== $name $(date +%T) stage $st map $map game $gd load $(sysctl -n vm.loadavg) games $(pgrep -x bms_osx | wc -l | tr -d ' ')" | tee -a $L/ev/log.txt
python3 -I $W/stutterwalk.py $S $L/ev/$name --cold --menu 10 -- -metal -mtl_noshippedshaders "$@" > $L/ev/$name.driver.log 2>&1
echo "   rc $? $(date +%T) load $(sysctl -n vm.loadavg) games $(pgrep -x bms_osx | wc -l | tr -d ' ')" | tee -a $L/ev/log.txt
