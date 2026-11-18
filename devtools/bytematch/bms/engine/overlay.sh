#!/bin/bash
# Working-tree overlay of this lane's open requests in other lanes' paths (none of it is committed
# here): IPrediction, IGameTypes, SourceAppInfo, the SendProp offset flags, gametrace.h without CTraceListData, int GetBrushInfo and the IVDebugOverlay slot 7 (bms-headers-r2), and a copy of bms-ccl-world-b's IVRenderView top-view request. The numbers in
# lane-engine-r3.md are measured with it applied. Everything else is in bms-xengine 79fb2cc9.
# usage: overlay.sh        apply
#        overlay.sh -R     revert
cd "$(dirname "$0")/../../../.."
R=devtools/bytematch/bms/requests
P="$R/engine-iprediction-server-ticks.patch $R/engine-igametypes.patch $R/engine-sourceappinfo-bms.patch $R/engine-ivrenderview-topview.patch $R/engine-dt-send-netvar-flags.patch $R/engine-gametrace-tracelistdata.patch $R/engine-ienginetrace-getbrushinfo.patch $R/engine-ivdebugoverlay-slot7.patch"
if [ "${1:-}" = -R ]; then
  for p in $P; do git apply -R "$p"; done
  echo "overlay reverted"; exit
fi
for p in $P; do git apply "$p"; done
echo "overlay applied"
