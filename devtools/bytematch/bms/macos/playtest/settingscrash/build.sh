#!/bin/bash
# Lane bms-r13-settingscrash: clone int37's build once, configure from the lane worktree, build BlackMesaUI.
# usage: build.sh [clone] ; extra CXXFLAGS via BMSUI_EXTRA (test hook build only)
B=/Volumes/Expansion/mac-ports/blackmesa-work; L=$B/bms-r13-settingscrash
cd $B/worktrees/bms-r13-settingscrash || exit 1
mkdir -p $L/tmp
export TMPDIR=$L/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-r13sc
rm -f $L/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $L/darwin-arm64 ] || cp -c -R $B/int37/darwin-arm64 $L/darwin-arm64 || { echo "clone fail" > $L/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$L/darwin-arm64 > $L/configure.log 2>&1 || { echo "configure fail" > $L/build.done; exit 1; }
	echo "configure done $(date)"
fi
python3 waf build -j4 --targets=${TARGETS:-BlackMesaUI} > $L/build-$(date +%H%M%S).log 2>&1
rc=$?
echo "build rc $rc $(date)"
echo "build $rc" > $L/build.done
