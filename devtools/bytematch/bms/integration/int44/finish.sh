#!/bin/bash
# int44: wait for the build, stage, quick checks, then copy the user's data once their game is closed, rename to mac-game.
B=/Volumes/Expansion/mac-ports/blackmesa-work; R=$B/worktrees/bms-int-44; D=$R/devtools/bytematch/bms/integration/int44
until [ -f $B/int44/build.done ]; do sleep 15; done
cat $B/int44/build.done; grep -q "^build 0" $B/int44/build.done || exit 1
cd $R && bash $D/stage_step.sh > $B/int44/stage-arm64.log 2>&1; cat $B/int44/stage.done
grep -q "^stage 0 bshift 0" $B/int44/stage.done || exit 1
python3 devtools/bytematch/bms/macos/metal/shipped.py check --work $B/int44/tmp/shipped $R $B/int44/staging-game/game/bin 2>&1 | tail -1 | tee $B/int44/evidence/shipped-check.txt
python3 devtools/bytematch/bms/integration/int23/loadtest.py $B/int44/staging-game/game $B/int33/tools/loadtest-arm64 $B/int44/loadtest/arm64-staged 2>&1 | tail -1
while pgrep -f "^/Volumes/.*/mac-game/game/bms_osx" >/dev/null; do echo "user game running $(date +%H:%M)"; sleep 60; done
python3 devtools/bytematch/bms/integration/int33/copy_userdata.py $B/int44/staging-game/game $B/int43/mac-game/game > $B/int44/evidence/userdata-copy.log 2>&1; echo "copy rc $?"; grep -E "^bms:|mismatch" $B/int44/evidence/userdata-copy.log
pgrep -f "^/Volumes/.*/mac-game/game/bms_osx" >/dev/null && { echo "game started during copy; not renaming"; exit 1; }
mv $B/int44/staging-game $B/int44/mac-game && echo "int44 ready $(date +%H:%M)"
python3 devtools/bytematch/bms/macos/install/install.py $B/int44/mac-game/game && echo "int44 installed in the Steam library $(date +%H:%M)"
