#!/bin/bash
# Build BlackMesaUI with the test hook (tools/uihook.inc via addhook.py) on top of the worktree's current source, then
# restore the source. usage: buildhook.sh <suffix>  -> ui/BlackMesaUI-hook<suffix>.dylib
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-settingscrash
cd /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r13-settingscrash || exit 1
cp blackmesaui/BlackMesaUIInstance.cpp $L/tmp/BlackMesaUIInstance.cpp.keep
cp $L/tools/uihook.inc blackmesaui/uihook.inc && python3 $L/tools/addhook.py || exit 1
$L/build.sh > $L/build-step2.log 2>&1; cat $L/build.done
cp $L/tmp/BlackMesaUIInstance.cpp.keep blackmesaui/BlackMesaUIInstance.cpp; rm -f blackmesaui/uihook.inc
git status --short
$L/tools/fixui.sh $L/darwin-arm64/game/bin/BlackMesaUI.dylib $L/ui/BlackMesaUI-hook${1}.dylib
strings $L/ui/BlackMesaUI-hook${1}.dylib | grep -c 'uihook] scope'
