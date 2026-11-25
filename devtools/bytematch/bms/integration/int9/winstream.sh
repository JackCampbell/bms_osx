#!/bin/bash
# usage: winstream.sh <stream A|B|C|D> <worktree> <prefix> -- build9.py args...
S=$1; WT=$2; PFX=$3; shift 4
W=/Volumes/Expansion/mac-ports/blackmesa-work
export BMS_INT9_PREFIX=$W/windows/prefix-$PFX BMS_INT9_OUT=$W/windows/int9-out/$S BMS_INT9_PDB=$TMPDIR/bms-int9-pdb-$S
mkdir -p $BMS_INT9_OUT
cd $WT && exec python3 -u devtools/bytematch/bms/win9/build9.py "$@" >> $BMS_INT9_OUT/build.log 2>&1
