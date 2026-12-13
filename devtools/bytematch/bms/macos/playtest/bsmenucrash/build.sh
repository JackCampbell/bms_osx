#!/bin/bash
# Lane bms-r16-bsmenucrash: clone int48's out dir once (int51's build), configure from the lane worktree, build BlackMesaUI.
B=/Volumes/Expansion/mac-ports/blackmesa-work; L=$B/bms-r16-bsmenucrash
cd /Users/yashsingh/.t3/worktrees/source-engine/t3-9e398354-b60de5a757e77b46 || exit 1
export TMPDIR=$L/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-r16bm
rm -f $L/build.done
echo "start $(date) load $(sysctl -n vm.loadavg) head $(git rev-parse --short HEAD)"
if [ "$1" = clone ]; then
	[ -e $L/darwin-arm64 ] || cp -c -R $B/int48/darwin-arm64 $L/darwin-arm64 || { echo "clone fail" > $L/build.done; exit 1; }
	echo "clone done $(date)"
	python3 waf configure --bms-arch=arm64 --out=$L/darwin-arm64 > $L/configure.log 2>&1 || { echo "configure fail" > $L/build.done; exit 1; }
	echo "configure done $(date)"
fi
python3 waf build -j${J:-6} --targets=${TARGETS:-BlackMesaUI} > $L/build-$(date +%H%M%S).log 2>&1
rc=$?
echo "build rc $rc $(date)"
echo "build $rc" > $L/build.done
