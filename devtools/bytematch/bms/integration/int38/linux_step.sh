#!/bin/bash
# Integration 38: Linux i386 proof for the one Linux-built file the merge touches (blackmesaui/BlackMesaUIInstance.cpp,
# and so its moc object), rebuilt from the bms-int-38 worktree with linux_proof.sh and compared with integration 22's objects.
# Detached; rc in int38/linux.done.
B=/Volumes/Expansion/mac-ports/blackmesa-work
export TMPDIR=$B/int38/tmp
rm -f $B/int38/linux.done
echo "linux start $(date) load $(sysctl -n vm.loadavg) head $(git -C $B/worktrees/bms-int-38 rev-parse --short HEAD)"
PATTERN=${PATTERN:-'blackmesaui/BlackMesaUIInstance\.cpp|BlackMesaUIInstance\.cpp'} \
  OUT=${OUT:-$B/int38/linux} LANE_NAME=bms-int-38 bash $B/worktrees/bms-int-38/devtools/bytematch/bms/macos/metal/linux_proof.sh
rc=$?
echo "linux rc $rc $(date)"
echo "linux $rc" > $B/int38/linux.done
