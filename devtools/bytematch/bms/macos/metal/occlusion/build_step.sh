#!/bin/bash
# Lane bms-r13-occlusion: build dir = APFS clone of int36/darwin-arm64, configured from the lane worktree.
# usage: [LANE=<lane>] build_step.sh [clone]   (TARGETS=client,libtometal by default). Detached; rc in $L/build.done
B=/Volumes/Expansion/mac-ports/blackmesa-work
LANE=${LANE:-bms-r13-occlusion}
L=$B/$LANE
cd $B/worktrees/$LANE || exit 1
export TMPDIR=$L/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-$LANE
rm -f $L/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $L/darwin-arm64 ] && { echo exists; echo "clone fail" > $L/build.done; exit 1; }
	cp -c -R $B/int36/darwin-arm64 $L/darwin-arm64 || { echo "clone fail" > $L/build.done; exit 1; }
	python3 waf configure --bms-arch=arm64 --out=$L/darwin-arm64 > $L/configure.log 2>&1 || { echo "configure fail" > $L/build.done; exit 1; }
	echo "configure done $(date)"
fi
n=$(ls $L/build*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j${JOBS:-8} --targets=${TARGETS:-client,libtometal} > $L/build$((n+1)).log 2>&1
rc=$?
echo "build rc $rc $(date) load $(sysctl -n vm.loadavg)"
echo "build $rc" > $L/build.done
