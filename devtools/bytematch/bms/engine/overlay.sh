#!/bin/bash
# Working-tree overlay of this lane's open requests in other lanes' paths (none of it is committed
# here). The numbers in lane-engine-r3.md are measured with it applied.
# Open (bms-headers-r2): engine-bspfile-brush-lightmap-dim.patch. The builddisp, disp lightmap, budget panel,
# depth-mode, savegame-version and int BuildWorldLists requests are on bms-headers-r2 (merged at d46ec85b).
# The dt_send.h and bspfile.h level-flag requests only add defines that engine/dt.cpp and
# engine/modelloader.cpp provide as fallbacks.
# usage: overlay.sh        apply
#        overlay.sh -R     revert
cd "$(dirname "$0")/../../../.."
R=devtools/bytematch/bms/requests
P="$R/engine-bspfile-brush-lightmap-dim.patch"
if [ "${1:-}" = -R ]; then
  for p in $(echo $P | tr " " "\n" | tail -r); do git apply -R "$p"; done
  echo "overlay reverted"; exit
fi
for p in $P; do git apply "$p"; done
echo "overlay applied"
