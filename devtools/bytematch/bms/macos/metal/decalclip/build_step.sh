#!/bin/bash
# Lane bms-r13-decalclip (from bms-r13-blackgrass): build dir = APFS clone of int38/darwin-arm64, configured from the lane worktree.
# usage: build_step.sh [clone]   (TARGETS=libtometal by default). Detached; rc in $L/build.done
B=/Volumes/Expansion/mac-ports/blackmesa-work
L=$B/bms-r13-decalclip
cd $B/worktrees/bms-r13-decalclip || exit 1
export TMPDIR=$L/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-r13dc
rm -f $L/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $L/darwin-arm64 ] && { echo exists; echo "clone fail" > $L/build.done; exit 1; }
	cp -c -R $B/int38/darwin-arm64 $L/darwin-arm64 || { echo "clone fail" > $L/build.done; exit 1; }
	python3 waf configure --bms-arch=arm64 --out=$L/darwin-arm64 > $L/configure.log 2>&1 || { echo "configure fail" > $L/build.done; exit 1; }
	echo "configure done $(date)"
fi
n=$(ls $L/build[0-9]*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j${JOBS:-8} --targets=${TARGETS:-libtometal} > $L/build$((n+1)).log 2>&1
rc=$?
echo "build rc $rc $(date) load $(sysctl -n vm.loadavg)"
echo "build $rc" > $L/build.done
