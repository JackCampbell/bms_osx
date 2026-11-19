#!/bin/bash
# Working-tree overlay of this lane's open requests in other lanes' paths (none of it is committed
# here). The numbers in lane-engine-r3.md are measured with it applied.
# Open: engine-netmessages-signonstate-mapname.patch (bms-headers-r2; engine/ needs it to compile).
# usage: overlay.sh        apply
#        overlay.sh -R     revert
cd "$(dirname "$0")/../../../.."
P=devtools/bytematch/bms/requests/engine-netmessages-signonstate-mapname.patch
if [ "${1:-}" = -R ]; then
  git apply -R "$P" && echo "overlay reverted"; exit
fi
git apply "$P" && echo "overlay applied"
