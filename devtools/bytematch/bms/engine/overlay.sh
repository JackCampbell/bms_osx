#!/bin/bash
# Working-tree overlay of this lane's open requests in other lanes' paths (none of it is committed
# here). The numbers in lane-engine-r3.md are measured with it applied.
# Currently empty: everything requested has landed in bms-headers-r2 (90739448).
# usage: overlay.sh        apply
#        overlay.sh -R     revert
cd "$(dirname "$0")/../../../.."
if [ "${1:-}" = -R ]; then
  echo "overlay reverted (empty)"; exit
fi
echo "overlay applied (empty)"
