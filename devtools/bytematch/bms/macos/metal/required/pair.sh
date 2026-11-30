#!/bin/bash
# pair.sh <tag> <map> [gamedir] [extra...]: before (stage b) then after (stage a), back to back.
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-required
tag=$1; map=$2; gd=${3:-bms}; shift 3 2>/dev/null || shift $#
export STUT_BLOCK_TIMEOUT=${STUT_BLOCK_TIMEOUT:-15}
$L/run.sh b $tag-before $map $gd "$@"
$L/run.sh a $tag-after $map $gd "$@"
echo "PAIR_DONE $tag" >> $L/ev/log.txt
