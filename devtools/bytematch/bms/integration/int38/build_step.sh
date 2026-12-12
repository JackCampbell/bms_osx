#!/bin/bash
# Integration 38: int38/darwin-arm64 is an APFS clone of int37's build; configure it from the bms-int-38 worktree and
# build the target the merge changed: BlackMesaUI (blackmesaui/BlackMesaUIInstance.cpp only).
# usage: build_step.sh [clone]
B=/Volumes/Expansion/mac-ports/blackmesa-work
cd /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-38 || exit 1
export TMPDIR=$B/int38/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-int38
rm -f $B/int38/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $B/int38/darwin-arm64 ] && { echo "int38/darwin-arm64 exists"; echo "clone fail" > $B/int38/build.done; exit 1; }
	cp -c -R $B/int37/darwin-arm64 $B/int38/darwin-arm64 || { echo "clone fail" > $B/int38/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$B/int38/darwin-arm64 > $B/int38/darwin-arm64-configure.log 2>&1
	configure=$?
	echo "configure rc $configure $(date)"
	[ $configure = 0 ] || { echo "configure $configure build -" > $B/int38/build.done; exit 1; }
fi
n=$(ls $B/int38/darwin-arm64-build*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j4 --targets=${TARGETS:-BlackMesaUI} > $B/int38/darwin-arm64-build$((n+1)).log 2>&1
build=$?
echo "build rc $build $(date) load $(sysctl -n vm.loadavg)"
echo "build $build" > $B/int38/build.done
