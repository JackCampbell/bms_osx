#!/bin/bash
# Lane bms-r13-occlusion: Linux i386 proof for the one Linux-built file this branch edits (the OSX-guarded tracker trace),
# rebuilt with linux_proof.sh and compared with integration 22's object. Detached; rc in $L/linux.done.
B=/Volumes/Expansion/mac-ports/blackmesa-work
L=$B/bms-r13-occlusion
export TMPDIR=$L/tmp
rm -f $L/linux.done
echo "linux start $(date) load $(sysctl -n vm.loadavg) head $(git -C $B/worktrees/bms-r13-occlusion rev-parse --short HEAD)"
PATTERN='init_0265_r_occlusion_tracker_enabled\.cpp' OUT=$L/linux LANE_NAME=bms-r13-occlusion \
  bash $B/worktrees/bms-r13-occlusion/devtools/bytematch/bms/macos/metal/linux_proof.sh
rc=$?
echo "linux rc $rc $(date)"
echo "linux $rc" > $L/linux.done
