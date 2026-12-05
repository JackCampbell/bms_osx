#!/bin/bash
# Integration 41: int41/darwin-arm64 is an APFS clone of int40's build; configure it from the bms-int-41 worktree and
# build only the engine (bms-r13-soundhitch changes engine/audio only; no tometal or shader change, so the shipped
# Metal libraries are int39's, carried over by the clone).
# usage: build_step.sh [clone]   Detached; rc in int41/build.done
B=/Volumes/Expansion/mac-ports/blackmesa-work
cd $B/worktrees/bms-int-41 || exit 1
export TMPDIR=$B/int41/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-int41
rm -f $B/int41/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $B/int41/darwin-arm64 ] && { echo "int41/darwin-arm64 exists"; echo "clone fail" > $B/int41/build.done; exit 1; }
	cp -c -R $B/int40/darwin-arm64 $B/int41/darwin-arm64 || { echo "clone fail" > $B/int41/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$B/int41/darwin-arm64 > $B/int41/darwin-arm64-configure.log 2>&1
	configure=$?
	echo "configure rc $configure $(date)"
	[ $configure = 0 ] || { echo "configure $configure build -" > $B/int41/build.done; exit 1; }
fi
n=$(ls $B/int41/darwin-arm64-build*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j4 ${TARGETS:+--targets=$TARGETS} > $B/int41/darwin-arm64-build$((n+1)).log 2>&1
build=$?
echo "build rc $build $(date) load $(sysctl -n vm.loadavg)"
echo "build $build" > $B/int41/build.done
