#!/bin/bash
# Runs linux_proof.sh with the client PCHs kept in the page cache (memory note: Linux PCH stall on the USB drive).
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r12-flicker
( while [ ! -f $L/linux.done ]; do cat /Volumes/Expansion/mac-ports/blackmesa-work/int22/objs/*client*/*.gch > /dev/null 2>&1; sleep 20; done ) &
LANE_NAME=bms-r12-flicker bash $L/tools/linux_proof.sh > $L/linux-proof.log 2>&1
echo "rc $?" > $L/linux.done
