#!/bin/bash
# Lane bms-r13-waterpixel: build dir = APFS clone of int42/darwin-arm64, configured from the lane worktree.
# usage: build_step.sh [clone]   (TARGETS=materialsystem by default). Run detached; rc in $L/build.done
B=/Volumes/Expansion/mac-ports/blackmesa-work
L=$B/bms-r13-waterpixel
cd $B/worktrees/bms-r13-waterpixel || exit 1
mkdir -p $L/tmp
export TMPDIR=$L/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-r13wp
rm -f $L/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $L/darwin-arm64 ] && { echo exists; echo "clone fail" > $L/build.done; exit 1; }
	cp -c -R $B/int42/darwin-arm64 $L/darwin-arm64 || { echo "clone fail" > $L/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$L/darwin-arm64 > $L/configure.log 2>&1 || { echo "configure fail" > $L/build.done; exit 1; }
	echo "configure done $(date)"
fi
n=$(ls $L/build*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j${JOBS:-8} --targets=${TARGETS:-materialsystem} > $L/build$((n+1)).log 2>&1
rc=$?
echo "build rc $rc $(date) load $(sysctl -n vm.loadavg)"
echo "build $rc" > $L/build.done
