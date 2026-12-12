#!/bin/bash
# Integration 44: stage the arm64 build into int44/staging-game (renamed to mac-game only at
# the very end). Detached (nohup): log int44/stage-arm64.log, exit codes in int44/stage.done.
# usage: stage_step.sh [<folder name under int44>, default staging-game] 
B=/Volumes/Expansion/mac-ports/blackmesa-work
S=$B/int44/${1:-staging-game}
R=$B/worktrees/bms-int-44
export TMPDIR=$B/int44/tmp PYTHONDONTWRITEBYTECODE=1
rm -f $B/int44/stage.done
echo "stage start $(date) load $(sysctl -n vm.loadavg) head $(git -C $R rev-parse --short HEAD)"
[ -e $S ] && { echo "$S exists"; echo "stage exists" > $B/int44/stage.done; exit 1; }
bash $R/devtools/bytematch/bms/macos/build/stage.sh $B/int44/darwin-arm64 $S
stage=$?
echo "stage rc $stage $(date)"
bshift=-
if [ $stage = 0 ]; then
	python3 -u $R/devtools/bytematch/bms/integration/int33/bshift_setup.py $S/game
	bshift=$?
	echo "bshift rc $bshift $(date) load $(sysctl -n vm.loadavg)"
fi
echo "stage $stage bshift $bshift" > $B/int44/stage.done
