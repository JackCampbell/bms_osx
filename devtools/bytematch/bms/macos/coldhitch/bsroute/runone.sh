#!/bin/sh
# runone.sh <name> [flags...]
n=$1; shift
rm -f /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/$n.done
python3 -I /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/run.py $n "/Volumes/Expansion/mac-ports/blackmesa-work/bms-r16-bsdialogue/lib/steamapps/common/Black Mesa" "/Volumes/Expansion/mac-ports/blackmesa-work/bms-r16-bsdialogue/lib/steamapps/workshop/content/362890/2424633574/bshift" ${CFG:-/Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/cfgs/r17.cfg} 1500 "$@" > /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/$n.log 2>&1
touch /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/$n.done
