#!/bin/bash
# Working-tree overlay of this lane's open requests in other lanes' paths (none of it is committed
# here). The numbers in lane-engine-r3.md are measured with it applied.
# Open (bms-headers-r2): engine-builddisp-adjustsurfpointdata.patch (taken in 17f7a7a8, not merged here yet),
# engine-bspfile-disp-lightmap-dim.patch, engine-budgetpanel-height.patch, engine-ivrenderview-depthmodes.patch,
# engine-savegame-version.patch, engine-bspfile-brush-lightmap-dim.patch (after the disp one),
# engine-ivrenderview-buildworldlists-mode.patch (after the depthmodes one);
# (engine/gl_rsurf.cpp's depth modes are committed since session 11; they need ERenderDepthMode 4-6, on bms-headers-r2 since e15ca8f4.) The dt_send.h and bspfile.h level-flag
# requests only add defines that engine/dt.cpp and engine/modelloader.cpp provide as fallbacks.
# usage: overlay.sh        apply
#        overlay.sh -R     revert
cd "$(dirname "$0")/../../../.."
R=devtools/bytematch/bms/requests
P="$R/engine-builddisp-adjustsurfpointdata.patch $R/engine-bspfile-disp-lightmap-dim.patch $R/engine-budgetpanel-height.patch $R/engine-ivrenderview-depthmodes.patch $R/engine-savegame-version.patch $R/engine-bspfile-brush-lightmap-dim.patch $R/engine-ivrenderview-buildworldlists-mode.patch"
if [ "${1:-}" = -R ]; then
  for p in $(echo $P | tr " " "\n" | tail -r); do git apply -R "$p"; done
  echo "overlay reverted"; exit
fi
for p in $P; do git apply "$p"; done
echo "overlay applied"
