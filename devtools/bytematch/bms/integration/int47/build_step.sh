#!/bin/bash
# Integration 45: int47/darwin-arm64 is an APFS clone of int46's build, configured from the bms-int-47 worktree:
# int46 + bms-r14-ivphang (terrain frame locks flushed when a virtual mesh is destroyed; IVP ring-walk backstop).
# usage: build_step.sh [clone]   Detached; rc in int47/build.done
B=/Volumes/Expansion/mac-ports/blackmesa-work
cd $B/worktrees/bms-int-47 || exit 1
export TMPDIR=$B/int47/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-int47
rm -f $B/int47/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $B/int47/darwin-arm64 ] && { echo "int47/darwin-arm64 exists"; echo "clone fail" > $B/int47/build.done; exit 1; }
	cp -c -R $B/int46/darwin-arm64 $B/int47/darwin-arm64 || { echo "clone fail" > $B/int47/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$B/int47/darwin-arm64 > $B/int47/darwin-arm64-configure.log 2>&1
	configure=$?
	echo "configure rc $configure $(date)"
	[ $configure = 0 ] || { echo "configure $configure build -" > $B/int47/build.done; exit 1; }
fi
n=$(ls $B/int47/darwin-arm64-build*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j4 ${TARGETS:+--targets=$TARGETS} > $B/int47/darwin-arm64-build$((n+1)).log 2>&1
build=$?
echo "build rc $build $(date) load $(sysctl -n vm.loadavg)"
echo "build $build" > $B/int47/build.done
