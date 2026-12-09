#!/bin/bash
# int45: wait for the build, stage, quick checks, rename to mac-game, then install into the Steam library once the
# user's game is closed. Saves and settings live in the Steam folder, so there is no user-data copy.
B=/Volumes/Expansion/mac-ports/blackmesa-work; R=$B/worktrees/bms-int-45; D=$R/devtools/bytematch/bms/integration/int45
until [ -f $B/int45/build.done ]; do sleep 15; done
cat $B/int45/build.done; grep -q "^build 0" $B/int45/build.done || exit 1
cd $R && bash $D/stage_step.sh > $B/int45/stage-arm64.log 2>&1; cat $B/int45/stage.done
grep -q "^stage 0 bshift 0" $B/int45/stage.done || exit 1
python3 devtools/bytematch/bms/macos/metal/shipped.py check --work $B/int45/tmp/shipped $R $B/int45/staging-game/game/bin 2>&1 | tail -1 | tee $B/int45/evidence/shipped-check.txt
python3 devtools/bytematch/bms/integration/int23/loadtest.py $B/int45/staging-game/game $B/int33/tools/loadtest-arm64 $B/int45/loadtest/arm64-staged 2>&1 | tail -1
mv $B/int45/staging-game $B/int45/mac-game && echo "int45 staged $(date +%H:%M)"
while pgrep -f "/bms_osx" >/dev/null; do echo "user game running $(date +%H:%M)"; sleep 60; done
python3 devtools/bytematch/bms/macos/install/install.py $B/int45/mac-game/game && echo "int45 installed in the Steam library $(date +%H:%M)"
