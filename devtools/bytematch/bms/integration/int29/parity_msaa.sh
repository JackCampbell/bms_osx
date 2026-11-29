#!/bin/bash
# Integration 29: the parity captures at 4x MSAA on the staged game, one renderer per call.
#   parity_msaa.sh <int29-dir> gl|metal
# Scene msaa4 (macos/parity/scenes.json) is compared with the shared references, now lane bms-r12-msaa's 4x ones.
# Scene xen_fog at 4x (the lane's scene file, copied to <int29-dir>/tools/scenes_msaa4.json: every scene at 4x) is
# compared with the lane's own 4x capture on the same renderer (its result after the fog fix), and with the shared
# 1x reference for the record. Metal runs with MTL_DEBUG_LAYER=1. Results: <int29-dir>/parity/<renderer>-*/.
set -u
[ $# = 2 ] || { sed -n 2,7p "$0"; exit 2; }
root=$(cd "$1" && pwd); renderer=$2
here=$(cd "$(dirname "$0")" && pwd)
P=$here/../../macos/parity
B=/Volumes/Expansion/mac-ports/blackmesa-work
refs=$B/bms-metal-parity/refs/gl
lane=$B/bms-r12-msaa/parity
export PYTHONDONTWRITEBYTECODE=1 BMS_STEAMSTUB=1 TMPDIR=$root/tmp
mkdir -p "$root/parity" "$root/tmp"
case $renderer in
	gl) extra=(); lanefog=$lane/fog-gl4; unset MTL_DEBUG_LAYER;;
	metal) extra=(-metal); lanefog=$lane/fog-metal4-val; export MTL_DEBUG_LAYER=1;;
	*) exit 2;;
esac
status=0
for scene in msaa4 xen_fog; do
	out=$root/parity/$renderer-$scene
	[ -e "$out" ] && { echo "$out exists"; exit 2; }
	file=()
	[ $scene = xen_fog ] && file=(--scene-file "$root/tools/scenes_msaa4.json")
	echo "== $renderer $scene $(date +%T) load $(sysctl -n vm.loadavg)"
	"$P/capture.sh" "$root/staging-game/game" "$out" --scenes $scene ${file[@]+"${file[@]}"} -- ${extra[@]+"${extra[@]}"} || status=1
	grep -h 'MSAA' "$out/$scene/console.log" "$out/$scene/stdout.log" 2>/dev/null | sed 's/^.*MSAA/MSAA/' | sort | uniq -c
	if [ $renderer = metal ]; then
		echo "validation: $(grep -h 'Validation Enabled' "$out/$scene/stdout.log" | sort -u | head -3)"
		echo "validation reports: $(grep -ciE 'failed assertion|-\[MTLDebug|_MTLDebug.*validate|Validation Error' "$out/$scene/stdout.log")"
	fi
done
echo "== msaa4 against the shared 4x references"	# compare.py runs itself in the parity venv
python3 "$P/compare.py" "$refs" "$root/parity/$renderer-msaa4" --scenes msaa4 || status=1
echo "== xen_fog 4x against the lane's 4x capture ($lanefog)"
python3 "$P/compare.py" "$lanefog" "$root/parity/$renderer-xen_fog" --scenes xen_fog --out "$root/parity/$renderer-xen_fog/compare-lane4x" || status=1
echo "== xen_fog 4x against the 1x reference (differences expected: MSAA edges, grass, water)"
python3 "$P/compare.py" "$refs" "$root/parity/$renderer-xen_fog" --scenes xen_fog --out "$root/parity/$renderer-xen_fog/compare-1x" || true
echo "== end $renderer $(date +%T) status $status"
exit $status
