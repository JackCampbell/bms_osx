#!/bin/bash
# Working-tree overlay of this lane's open requests in other lanes' paths (none of it is committed
# here). The numbers in lane-engine-r3.md are measured with it applied.
# - headers-enginesound-engine.patch (bms-headers-r2): header half only; the engine half is committed.
# - engine-matsysconfig-nowindowborder.patch (bms-headers-r2): NO_WINDOW_BORDER flag and accessor.
# usage: overlay.sh        apply
#        overlay.sh -R     revert
cd "$(dirname "$0")/../../../.."
R=devtools/bytematch/bms/requests
if [ "${1:-}" = -R ]; then
  git apply -R --include='public/*' $R/headers-enginesound-engine.patch
  git apply -R $R/engine-matsysconfig-nowindowborder.patch
  echo "overlay reverted"; exit
fi
git apply --include='public/*' $R/headers-enginesound-engine.patch
git apply $R/engine-matsysconfig-nowindowborder.patch
echo "overlay applied"
