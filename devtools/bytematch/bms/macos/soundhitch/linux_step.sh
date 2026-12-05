#!/bin/bash
# Lane bms-r13-soundhitch: Linux i386 proof for the two Linux-built files the fix touches (snd_wave_source.cpp,
# snd_wave_mixer.cpp), rebuilt from this worktree with linux_proof.sh and compared with integration 22's objects.
# Detached; rc in <lane>/linux.done.
B=/Volumes/Expansion/mac-ports/blackmesa-work
L=$B/bms-r13-soundhitch
W=$(cd "$(dirname "$0")/../../../../.." && pwd)
mkdir -p $L/tmp; export TMPDIR=$L/tmp
rm -f $L/linux.done
echo "linux start $(date) load $(sysctl -n vm.loadavg) head $(git -C $W rev-parse --short HEAD)"
PATTERN='audio/private/snd_wave_source\.cpp|audio/private/snd_wave_mixer\.cpp' \
  OUT=$L/linux LANE_NAME=bms-r13-soundhitch bash $W/devtools/bytematch/bms/macos/metal/linux_proof.sh
rc=$?
echo "linux rc $rc $(date)"
echo "linux $rc" > $L/linux.done
