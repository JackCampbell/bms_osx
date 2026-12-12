#!/bin/bash
# Integration 36: Linux i386 proof for every Linux-built file the merge touches (playhitch's five + its two headers),
# rebuilt from the bms-int-36 worktree with linux_proof.sh and compared with integration 22's objects. Detached; rc in int36/linux.done.
B=/Volumes/Expansion/mac-ports/blackmesa-work
export TMPDIR=$B/int36/tmp
rm -f $B/int36/linux.done
echo "linux start $(date) load $(sysctl -n vm.loadavg) head $(git -C /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-36 rev-parse --short HEAD)"
PATTERN='engine/host\.cpp|engine/sys_dll2\.cpp|engine/sys_engine\.cpp|engine/sys_getmodes\.cpp|filesystem/filesystem_stdio\.cpp|materialsystem/cmaterialsystem\.cpp|filesystem_io_osx\.h|matqueuetimes_osx\.h' \
  OUT=$B/int36/linux LANE_NAME=bms-int-36 bash /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-36/devtools/bytematch/bms/macos/metal/linux_proof.sh
rc=$?
echo "linux rc $rc $(date)"
echo "linux $rc" > $B/int36/linux.done
