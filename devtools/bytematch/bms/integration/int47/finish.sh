#!/bin/bash
# int47: wait for the build, stage, quick checks, rename to mac-game, then install into the Steam library once the
# user's game is closed. Saves and settings live in the Steam folder, so there is no user-data copy.
B=/Volumes/Expansion/mac-ports/blackmesa-work; R=$B/worktrees/bms-int-47; D=$R/devtools/bytematch/bms/integration/int47
until [ -f $B/int47/build.done ]; do sleep 15; done
cat $B/int47/build.done; grep -q "^build 0" $B/int47/build.done || exit 1
cd $R && bash $D/stage_step.sh > $B/int47/stage-arm64.log 2>&1; cat $B/int47/stage.done
grep -q "^stage 0 bshift 0" $B/int47/stage.done || exit 1
python3 devtools/bytematch/bms/macos/metal/shipped.py check --work $B/int47/tmp/shipped $R $B/int47/staging-game/game/bin 2>&1 | tail -1 | tee $B/int47/evidence/shipped-check.txt
python3 devtools/bytematch/bms/integration/int23/loadtest.py $B/int47/staging-game/game $B/int33/tools/loadtest-arm64 $B/int47/loadtest/arm64-staged 2>&1 | tail -1
mv $B/int47/staging-game $B/int47/mac-game && echo "int47 staged $(date +%H:%M)"
while pgrep -f "[S]teamLibrary/steamapps/common/Black Mesa/bms_osx" >/dev/null; do echo "user game running $(date +%H:%M)"; sleep 60; done
python3 devtools/bytematch/bms/macos/install/install.py $B/int47/mac-game/game && echo "int47 installed in the Steam library $(date +%H:%M)"
