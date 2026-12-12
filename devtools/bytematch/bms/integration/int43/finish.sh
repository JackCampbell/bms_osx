#!/bin/bash
# int43: wait for the build, stage, quick checks, then copy the user's data once their game is closed, rename to mac-game.
B=/Volumes/Expansion/mac-ports/blackmesa-work; R=$B/worktrees/bms-int-43; D=$R/devtools/bytematch/bms/integration/int43
until [ -f $B/int43/build.done ]; do sleep 15; done
cat $B/int43/build.done; grep -q "^build 0" $B/int43/build.done || exit 1
cd $R && bash $D/stage_step.sh > $B/int43/stage-arm64.log 2>&1; cat $B/int43/stage.done
grep -q "^stage 0 bshift 0" $B/int43/stage.done || exit 1
python3 devtools/bytematch/bms/macos/metal/shipped.py check --work $B/int43/tmp/shipped $R $B/int43/staging-game/game/bin 2>&1 | tail -1 | tee $B/int43/evidence/shipped-check.txt
python3 devtools/bytematch/bms/integration/int23/loadtest.py $B/int43/staging-game/game $B/int33/tools/loadtest-arm64 $B/int43/loadtest/arm64-staged 2>&1 | tail -1
while pgrep -f "^/Volumes/.*/mac-game/game/bms_osx" >/dev/null; do echo "user game running $(date +%H:%M)"; sleep 60; done
python3 devtools/bytematch/bms/integration/int33/copy_userdata.py $B/int43/staging-game/game $B/int42/mac-game/game > $B/int43/evidence/userdata-copy.log 2>&1; echo "copy rc $?"; grep -E "^bms:|mismatch" $B/int43/evidence/userdata-copy.log
pgrep -f "^/Volumes/.*/mac-game/game/bms_osx" >/dev/null && { echo "game started during copy; not renaming"; exit 1; }
mv $B/int43/staging-game $B/int43/mac-game && echo "int43 ready $(date +%H:%M)"
