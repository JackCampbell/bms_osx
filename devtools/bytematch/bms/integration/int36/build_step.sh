#!/bin/bash
# Integration 36: int36/darwin-arm64 is an APFS clone of int35's build; configure it from the bms-int-36 worktree and
# build the targets the merge changed (a full build recompiles everything from the new worktree path). Detached; rc in int36/build.done.
# usage: build_step.sh [clone]
B=/Volumes/Expansion/mac-ports/blackmesa-work
cd /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-36 || exit 1
export TMPDIR=$B/int36/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-int36
rm -f $B/int36/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $B/int36/darwin-arm64 ] && { echo "int36/darwin-arm64 exists"; echo "clone fail" > $B/int36/build.done; exit 1; }
	cp -c -R $B/int35/darwin-arm64 $B/int36/darwin-arm64 || { echo "clone fail" > $B/int36/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$B/int36/darwin-arm64 > $B/int36/darwin-arm64-configure.log 2>&1
	configure=$?
	echo "configure rc $configure $(date)"
	[ $configure = 0 ] || { echo "configure $configure build -" > $B/int36/build.done; exit 1; }
fi
n=$(ls $B/int36/darwin-arm64-build*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j4 --targets=${TARGETS:-libtometal,engine,engine_srv,materialsystem,materialsystem_srv,filesystem_stdio,dedicated,dedicated_srv} > $B/int36/darwin-arm64-build$((n+1)).log 2>&1
build=$?
echo "build rc $build $(date) load $(sysctl -n vm.loadavg)"
echo "build $build" > $B/int36/build.done
