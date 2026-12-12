#!/bin/bash
# Integration 42: stage the arm64 build into int42/staging-game (renamed to mac-game only at
# the very end). Detached (nohup): log int42/stage-arm64.log, exit codes in int42/stage.done.
# usage: stage_step.sh [<folder name under int42>, default staging-game] 
B=/Volumes/Expansion/mac-ports/blackmesa-work
S=$B/int42/${1:-staging-game}
R=$B/worktrees/bms-int-42
export TMPDIR=$B/int42/tmp PYTHONDONTWRITEBYTECODE=1
rm -f $B/int42/stage.done
echo "stage start $(date) load $(sysctl -n vm.loadavg) head $(git -C $R rev-parse --short HEAD)"
[ -e $S ] && { echo "$S exists"; echo "stage exists" > $B/int42/stage.done; exit 1; }
bash $R/devtools/bytematch/bms/macos/build/stage.sh $B/int42/darwin-arm64 $S
stage=$?
echo "stage rc $stage $(date)"
bshift=-
if [ $stage = 0 ]; then
	python3 -u $R/devtools/bytematch/bms/integration/int33/bshift_setup.py $S/game
	bshift=$?
	echo "bshift rc $bshift $(date) load $(sysctl -n vm.loadavg)"
fi
echo "stage $stage bshift $bshift" > $B/int42/stage.done
