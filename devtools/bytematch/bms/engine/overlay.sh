#!/bin/bash
# Working-tree overlay of this lane's open requests in other lanes' paths (none of it is committed
# here). The numbers in lane-engine-r3.md are measured with it applied.
# Open: engine-builddisp-adjustsurfpointdata.patch (bms-headers-r2). The dt_send.h and bspfile.h
# requests only add defines that engine/dt.cpp and engine/modelloader.cpp provide as fallbacks.
# usage: overlay.sh        apply
#        overlay.sh -R     revert
cd "$(dirname "$0")/../../../.."
P="devtools/bytematch/bms/requests/engine-builddisp-adjustsurfpointdata.patch"
if [ "${1:-}" = -R ]; then
  for p in $P; do git apply -R "$p"; done
  echo "overlay reverted"; exit
fi
for p in $P; do git apply "$p"; done
echo "overlay applied"
