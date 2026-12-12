#!/bin/bash
# Integration 37: Linux i386 proof for every Linux-built file the merge touches (occlusion tracker, vgui2 system_posix,
# gbprop, gbprop_debug, BlackMesaEngineKeyCodes), rebuilt from the bms-int-37 worktree with linux_proof.sh and compared with integration 22's objects. Detached; rc in int37/linux.done.
B=/Volumes/Expansion/mac-ports/blackmesa-work
export TMPDIR=$B/int37/tmp
rm -f $B/int37/linux.done
# (The first run used blackmesaui/BlackMesaEngineKeyCodes, which no dependency file names; the BlackMesaUI object
# was then proved alone with OUT=$B/int37/linux-bmui PATTERN=BlackMesaEngineKeyCodes.)
echo "linux start $(date) load $(sysctl -n vm.loadavg) head $(git -C /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-37 rev-parse --short HEAD)"
PATTERN=${PATTERN:-'game/client/bms/init_0265_r_occlusion_tracker_enabled\.cpp|vgui2/src/system_posix\.cpp|stdshaders/gbprop\.cpp|stdshaders/gbprop_debug\.cpp|BlackMesaEngineKeyCodes\.cpp'} \
  OUT=${OUT:-$B/int37/linux} LANE_NAME=bms-int-37 bash /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-37/devtools/bytematch/bms/macos/metal/linux_proof.sh
rc=$?
echo "linux rc $rc $(date)"
echo "linux $rc" > $B/int37/linux.done
