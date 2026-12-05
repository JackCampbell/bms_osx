#!/bin/bash
# Lane bms-r13-loadtime: build dir = APFS clone of int39/darwin-arm64 (made once by hand), configured from the lane
# worktree. usage: build_step.sh [configure]   (TARGETS=filesystem_stdio by default). Run detached; rc in $L/build.done
B=/Volumes/Expansion/mac-ports/blackmesa-work
L=$B/bms-r13-loadtime
cd $B/worktrees/bms-r13-loadtime || exit 1
mkdir -p $L/tmp
export TMPDIR=$L/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-r13lt
rm -f $L/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = configure ]; then
	python3 waf configure --bms-arch=arm64 --out=$L/darwin-arm64 > $L/configure.log 2>&1 || { echo "configure fail" > $L/build.done; exit 1; }
	echo "configure done $(date)"
fi
n=$(ls $L/build[0-9]*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j${JOBS:-6} --targets=${TARGETS:-filesystem_stdio} > $L/build$((n+1)).log 2>&1
rc=$?
echo "build rc $rc $(date) load $(sysctl -n vm.loadavg)"
echo "build $rc" > $L/build.done
