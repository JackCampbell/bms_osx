#!/bin/bash
# Build BlackMesaUI with the TEST-ONLY hook on top of the worktree's current source, restore the source, make it loadable
# from a stage.  usage: buildhook.sh <suffix>  -> ui/BlackMesaUI-hook<suffix>.dylib
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r16-bsmenucrash; W=/Users/yashsingh/.t3/worktrees/source-engine/t3-9e398354-b60de5a757e77b46
cd $W || exit 1
mkdir -p $L/ui
cp blackmesaui/BlackMesaUIInstance.cpp $L/tmp/BlackMesaUIInstance.cpp.keep
cp $W/devtools/bytematch/bms/macos/playtest/settingscrash/uihook.inc blackmesaui/uihook.inc && python3 $W/devtools/bytematch/bms/macos/playtest/bsmenucrash/addhook.py || exit 1
$W/devtools/bytematch/bms/macos/playtest/bsmenucrash/build.sh > $L/build-step.log 2>&1; cat $L/build.done
cp $L/tmp/BlackMesaUIInstance.cpp.keep blackmesaui/BlackMesaUIInstance.cpp; rm -f blackmesaui/uihook.inc
git status --short
$W/devtools/bytematch/bms/macos/playtest/settingscrash/fixui.sh $L/darwin-arm64/game/bin/BlackMesaUI.dylib $L/ui/BlackMesaUI-hook${1}.dylib
strings $L/ui/BlackMesaUI-hook${1}.dylib | grep -c 'uihook] scope'
