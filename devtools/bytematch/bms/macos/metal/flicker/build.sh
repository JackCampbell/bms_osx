#!/bin/bash
# build.sh <n> [targets]: configure (n=1) and build arm64 in bms-r12-flicker/darwin-arm64 (an APFS clone of int31's build).
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r12-flicker
cd /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r12-flicker || exit 1
export TMPDIR=$L/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-bms-r12-flicker
n=${1:-1}; targets=${2:-libtometal}
rm -f $L/build.done
echo "start $(date) load $(sysctl -n vm.loadavg)"
configure=-
if [ $n = 1 ]; then
	python3 waf configure --bms-arch=arm64 --out=$L/darwin-arm64 > $L/configure.log 2>&1
	configure=$?
	echo "configure rc $configure $(date)"
	[ $configure = 0 ] || { echo "configure $configure build -" > $L/build.done; exit 1; }
fi
python3 waf build -j4 --targets=$targets > $L/build-$n.log 2>&1
build=$?
echo "build rc $build $(date) load $(sysctl -n vm.loadavg)"
echo "configure $configure build $build" > $L/build.done
