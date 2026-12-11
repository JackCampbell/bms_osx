#!/bin/bash
# Lane bms-r14-gonarch: build dir = APFS clone of int45/darwin-arm64, configured from the lane worktree.
# usage: build_step.sh [clone]   (TARGETS=server by default). Run detached (nohup); rc in $L/build.done
B=/Volumes/Expansion/mac-ports/blackmesa-work; L=$B/bms-r14-gonarch
cd $B/worktrees/bms-r14-gonarch || exit 1
mkdir -p $L/tmp
export TMPDIR=$L/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-gonarch
rm -f $L/build.done
echo "start $(date) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $L/darwin-arm64 ] && { echo "exists"; echo "clone fail" > $L/build.done; exit 1; }
	cp -c -R $B/int45/darwin-arm64 $L/darwin-arm64 || { echo "clone fail" > $L/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$L/darwin-arm64 > $L/configure.log 2>&1 || { echo "configure fail" > $L/build.done; exit 1; }
	echo "configure done $(date)"
fi
n=$(ls $L/build[0-9]*.log 2>/dev/null | wc -l | tr -d ' ')
python3 waf build -j6 --targets=${TARGETS:-server} > $L/build$((n+1)).log 2>&1
rc=$?
echo "build rc $rc $(date)"
echo "build $rc" > $L/build.done
