#!/bin/bash
# build.sh <n> [targets]: configure (n=1) and build arm64 in bms-metal-required/darwin-arm64 (an APFS clone of int30's build).
# Detached (nohup): logs in the lane folder, exit codes in build.done.
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-required
cd /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-metal-required || exit 1
export TMPDIR=$L/tmp PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-bms-metal-required
n=${1:-1}; targets=${2:-}
rm -f $L/build.done
echo "start $(date) load $(sysctl -n vm.loadavg)"
configure=-
if [ $n = 1 ]; then
	python3 waf configure --bms-arch=arm64 --out=$L/darwin-arm64 > $L/configure.log 2>&1
	configure=$?
	echo "configure rc $configure $(date)"
	[ $configure = 0 ] || { echo "configure $configure build -" > $L/build.done; exit 1; }
fi
python3 waf build -j4 ${targets:+--targets=$targets} > $L/build-$n.log 2>&1
build=$?
echo "build rc $build $(date) load $(sysctl -n vm.loadavg)"
echo "configure $configure build $build" > $L/build.done
