#!/bin/sh
# coldpair.sh <name> <before|after>: uncached content clones + cold private Metal cache + cold Blue Shift pipelines, one route run.
n=$1; v=$2
CC="python3 -I /Users/yashsingh/.t3/worktrees/source-engine/t3-9907ff0a-00f12cf218eeea91/devtools/bytematch/bms/macos/coldhitch/coldcontent.py"
S="/Volumes/Expansion/mac-ports/blackmesa-work/bms-r16-bsdialogue/lib/steamapps/common/Black Mesa"; WS="/Volumes/Expansion/mac-ports/blackmesa-work/bms-r16-bsdialogue/lib/steamapps/workshop/content/362890/2424633574"
rm -f /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/$n.done
cp -p /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/filesystem_stdio.$v.dylib "$S/bin/filesystem_stdio.dylib"
taskpolicy -b $CC clone "$S" /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/content-stage > /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/$n.clone-stage.json 2>&1
taskpolicy -b $CC clone "$WS" /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/content-ws > /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/$n.clone-ws.json 2>&1
/Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/runone.sh $n --cold-mtl --cold-bs
taskpolicy -b $CC restore "$S" /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/content-stage > /dev/null 2>&1
taskpolicy -b $CC restore "$WS" /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/content-ws > /dev/null 2>&1
touch /Volumes/Expansion/mac-ports/blackmesa-work/bms-r17-coldhitch/$n.done
