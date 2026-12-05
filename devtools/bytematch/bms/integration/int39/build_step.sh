#!/bin/bash
# Integration 39: int39/darwin-arm64 is an APFS clone of int38's build; configure it from the bms-int-39 worktree and
# build the targets the merge changed: libtometal and the shipped Metal shader libraries
# (tometal_shipped: every vertex shader's MSL changes with bms-r13-decalclip's glsltomsl.cpp epilogue).
# usage: build_step.sh [clone]
B=/Volumes/Expansion/mac-ports/blackmesa-work
cd /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-39 || exit 1
export TMPDIR=$B/int39/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-int39
rm -f $B/int39/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $B/int39/darwin-arm64 ] && { echo "int39/darwin-arm64 exists"; echo "clone fail" > $B/int39/build.done; exit 1; }
	cp -c -R $B/int38/darwin-arm64 $B/int39/darwin-arm64 || { echo "clone fail" > $B/int39/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$B/int39/darwin-arm64 > $B/int39/darwin-arm64-configure.log 2>&1
	configure=$?
	echo "configure rc $configure $(date)"
	[ $configure = 0 ] || { echo "configure $configure build -" > $B/int39/build.done; exit 1; }
fi
n=$(ls $B/int39/darwin-arm64-build*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j4 --targets=${TARGETS:-libtometal,tometal_shipped} > $B/int39/darwin-arm64-build$((n+1)).log 2>&1
build=$?
echo "build rc $build $(date) load $(sysctl -n vm.loadavg)"
echo "build $build" > $B/int39/build.done
