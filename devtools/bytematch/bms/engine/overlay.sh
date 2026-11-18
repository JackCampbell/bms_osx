#!/bin/bash
# Working-tree overlay of this lane's open requests in other lanes' paths (none of it is committed
# here): the SendProp offset flags, gametrace.h without CTraceListData and int GetBrushInfo (bms-headers-r2). The numbers in
# lane-engine-r3.md are measured with it applied. Everything else is in bms-headers-r2 9f02e13e (merged).
# usage: overlay.sh        apply
#        overlay.sh -R     revert
cd "$(dirname "$0")/../../../.."
R=devtools/bytematch/bms/requests
P="$R/engine-dt-send-netvar-flags.patch $R/engine-gametrace-tracelistdata.patch $R/engine-ienginetrace-getbrushinfo.patch"
if [ "${1:-}" = -R ]; then
  for p in $P; do git apply -R "$p"; done
  echo "overlay reverted"; exit
fi
for p in $P; do git apply "$p"; done
echo "overlay applied"
