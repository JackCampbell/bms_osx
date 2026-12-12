#!/bin/bash
# Lane bms-r13-blackgrass: Linux i386 proof for the two OSX-guarded stdshader files (gbprop.cpp, gbprop_debug.cpp),
# rebuilt with linux_proof.sh and compared with integration 22's objects. Detached; rc in $L/linux.done.
B=/Volumes/Expansion/mac-ports/blackmesa-work
L=$B/bms-r13-blackgrass
export TMPDIR=$L/tmp
rm -f $L/linux.done
echo "linux start $(date) load $(sysctl -n vm.loadavg) head $(git -C $B/worktrees/bms-r13-blackgrass rev-parse --short HEAD)"
PATTERN='stdshaders/gbprop\.cpp|stdshaders/gbprop_debug\.cpp' OUT=$L/${LINUX_OUT:-linux} LANE_NAME=bms-r13-blackgrass \
  bash $B/worktrees/bms-r13-blackgrass/devtools/bytematch/bms/macos/metal/linux_proof.sh
rc=$?
echo "linux rc $rc $(date)"
echo "linux $rc" > $L/linux.done
