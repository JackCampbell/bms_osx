#!/bin/bash
# Integration 38: TEST-ONLY BlackMesaUI with the settings lane's UI hook (settingscrash/uihook.inc + addhook.py logic) on
# top of the bms-int-38 source, built in int38/darwin-arm64 AFTER staging, then the source is restored and the plain
# BlackMesaUI rebuilt, so the build dir ends as it was. Output: int38/smoke/ui/BlackMesaUI-hook.dylib (fixui.sh).
# Detached; rc in int38/hook.done.
B=/Volumes/Expansion/mac-ports/blackmesa-work
R=$B/worktrees/bms-int-38
T=$R/devtools/bytematch/bms/macos/playtest/settingscrash
cd $R || exit 1
export TMPDIR=$B/int38/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-int38
rm -f $B/int38/hook.done; mkdir -p $B/int38/smoke/ui
echo "hook start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
cp blackmesaui/BlackMesaUIInstance.cpp $B/int38/tmp/BlackMesaUIInstance.cpp.keep
cp $T/uihook.inc blackmesaui/uihook.inc
sed "s#worktrees/bms-r13-settingscrash#worktrees/bms-int-38#" $T/addhook.py > $B/int38/tmp/addhook.py && python3 $B/int38/tmp/addhook.py
add=$?
hook=-
if [ $add = 0 ]; then
	python3 waf build -j4 --targets=BlackMesaUI > $B/int38/hook-build.log 2>&1; hook=$?
	[ $hook = 0 ] && bash $T/fixui.sh $B/int38/darwin-arm64/game/bin/BlackMesaUI.dylib $B/int38/smoke/ui/BlackMesaUI-hook.dylib
fi
cp $B/int38/tmp/BlackMesaUIInstance.cpp.keep blackmesaui/BlackMesaUIInstance.cpp; rm -f blackmesaui/uihook.inc
touch blackmesaui/BlackMesaUIInstance.cpp
echo "source restored: $(git status --short blackmesaui | wc -l | tr -d ' ') changed files"
python3 waf build -j4 --targets=BlackMesaUI > $B/int38/hook-restore.log 2>&1; restore=$?
echo "hook rc add $add build $hook restore $restore $(date) hook strings $(strings $B/int38/smoke/ui/BlackMesaUI-hook.dylib 2>/dev/null | grep -c 'uihook')"
echo "add $add hook $hook restore $restore" > $B/int38/hook.done
