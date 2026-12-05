#!/bin/bash
# Lane bms-r13-loadtime: the cold/warm before/after set on one stage, back to back. Each cold run refuses (run.py)
# while the user's game runs; the set stops at the first refusal. Before = the int39 client and BMS_PREFETCH=0 (the
# lane's filesystem_stdio with its trace; the prefetch off), after = the lane's client and the prefetch on.
#   coldset.sh <stage> <run prefix> <client-before.dylib> <client-after.dylib>   (writes <lane>/runs/<prefix>.done)
set -u
B=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-loadtime
HERE=$(cd "$(dirname "$0")" && pwd)
S=$1; P=$2; CB=$3; CA=$4
run() {  # name client prefetch [run.py flags...]
	local name=$1 client=$2 pf=$3; shift 3
	python3 -I "$HERE/setfs.py" "$S" "$client" bms/bin/client.dylib > /dev/null || return 1
	python3 -I "$HERE/run.py" "$S" "$B/runs/$P-$name" --trace --menu --prefetch "$pf" "$@" > "$B/runs/$P-$name.out" 2>&1
	local rc=$?
	echo "$(date +%T) $name rc $rc $(tail -1 "$B/runs/$P-$name.out")" >> "$B/runs/$P.log"
	return $rc
}
rm -f "$B/runs/$P.done"
run c1-base "$CB" 0 --cold &&
run c2-pf "$CA" 1 --cold &&
run w1-pf "$CA" 1 &&
run w2-base "$CB" 0 &&
run c3-base "$CB" 0 --cold &&
run c4-pf "$CA" 1 --cold &&
run c5-pf-gl "$CA" 1 --cold -- -gl
echo "done rc $?" > "$B/runs/$P.done"
