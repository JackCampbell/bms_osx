#!/bin/bash
# Integration 43: int43/darwin-arm64 is an APFS clone of int42's build; configure it from the bms-int-43 worktree and
# build only materialsystem and engine (bms-r13-waterpixel, bms-r13-loadcrash; no tometal or shader change, so the shipped Metal libraries
# are int42's, carried over by the clone).
# usage: build_step.sh [clone]   Detached; rc in int43/build.done
B=/Volumes/Expansion/mac-ports/blackmesa-work
cd $B/worktrees/bms-int-43 || exit 1
export TMPDIR=$B/int43/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-int43
rm -f $B/int43/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $B/int43/darwin-arm64 ] && { echo "int43/darwin-arm64 exists"; echo "clone fail" > $B/int43/build.done; exit 1; }
	cp -c -R $B/int42/darwin-arm64 $B/int43/darwin-arm64 || { echo "clone fail" > $B/int43/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$B/int43/darwin-arm64 > $B/int43/darwin-arm64-configure.log 2>&1
	configure=$?
	echo "configure rc $configure $(date)"
	[ $configure = 0 ] || { echo "configure $configure build -" > $B/int43/build.done; exit 1; }
fi
n=$(ls $B/int43/darwin-arm64-build*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j4 ${TARGETS:+--targets=$TARGETS} > $B/int43/darwin-arm64-build$((n+1)).log 2>&1
build=$?
echo "build rc $build $(date) load $(sysctl -n vm.loadavg)"
echo "build $build" > $B/int43/build.done
