#!/bin/bash
# Integration 38 (lane bms-int-38): stage the arm64 build into int38/staging-game (renamed to mac-game only at
# the very end). Detached (nohup): log int38/stage-arm64.log, exit codes in int38/stage.done.
# usage: stage_step.sh [<folder name under int38>, default staging-game] 
B=/Volumes/Expansion/mac-ports/blackmesa-work
S=$B/int38/${1:-staging-game}
R=$B/worktrees/bms-int-38
export TMPDIR=$B/int38/tmp PYTHONDONTWRITEBYTECODE=1
rm -f $B/int38/stage.done
echo "stage start $(date) load $(sysctl -n vm.loadavg) head $(git -C $R rev-parse --short HEAD)"
[ -e $S ] && { echo "$S exists"; echo "stage exists" > $B/int38/stage.done; exit 1; }
bash $R/devtools/bytematch/bms/macos/build/stage.sh $B/int38/darwin-arm64 $S
stage=$?
echo "stage rc $stage $(date)"
bshift=-
if [ $stage = 0 ]; then
	python3 -u $R/devtools/bytematch/bms/integration/int33/bshift_setup.py $S/game
	bshift=$?
	echo "bshift rc $bshift $(date) load $(sysctl -n vm.loadavg)"
fi
echo "stage $stage bshift $bshift" > $B/int38/stage.done
