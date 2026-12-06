#!/bin/bash
# Integration 44: int44/darwin-arm64 is an APFS clone of int43's build; configure it from the bms-int-43 worktree and
# build everything (bms-r13-osxaudit-core changes tier1, so every module relinks; bms-r13-osxaudit-render adds 144 shaders, so tometal_shipped rebuilds the Metal libraries
# are int43's, carried over by the clone).
# usage: build_step.sh [clone]   Detached; rc in int44/build.done
B=/Volumes/Expansion/mac-ports/blackmesa-work
cd $B/worktrees/bms-int-43 || exit 1
export TMPDIR=$B/int44/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-int44
rm -f $B/int44/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $B/int44/darwin-arm64 ] && { echo "int44/darwin-arm64 exists"; echo "clone fail" > $B/int44/build.done; exit 1; }
	cp -c -R $B/int43/darwin-arm64 $B/int44/darwin-arm64 || { echo "clone fail" > $B/int44/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$B/int44/darwin-arm64 > $B/int44/darwin-arm64-configure.log 2>&1
	configure=$?
	echo "configure rc $configure $(date)"
	[ $configure = 0 ] || { echo "configure $configure build -" > $B/int44/build.done; exit 1; }
fi
n=$(ls $B/int44/darwin-arm64-build*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j4 ${TARGETS:+--targets=$TARGETS} > $B/int44/darwin-arm64-build$((n+1)).log 2>&1
build=$?
echo "build rc $build $(date) load $(sysctl -n vm.loadavg)"
echo "build $build" > $B/int44/build.done
