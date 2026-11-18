#!/bin/bash
# Working-tree overlay of the requests in other lanes' paths that the engine numbers are measured
# with (none of it is committed here). bms-headers-r2 and bms-tier-r2 are merged into this branch;
# what remains: bms-headers' tier1.h request and this lane's CUtlStringMap request (bms-tier-r3),
# this lane's IPrediction, CViewSetup, IGameTypes and SourceAppInfo requests (bms-headers-r2), and
# the image_env.sh fix (bms-build) that build_batch.sh needs when the stand-ins aren't mounted.
# usage: overlay.sh        apply
#        overlay.sh -R     revert
cd "$(dirname "$0")/../../../.."
R=devtools/bytematch/bms/requests
P="$R/headers-appsystem-tier1.patch $R/engine-build-image-env.patch $R/engine-iprediction-server-ticks.patch $R/engine-viewsetup-csgo.patch $R/engine-igametypes.patch $R/engine-utlstringmap-initsize.patch $R/engine-sourceappinfo-bms.patch"
if [ "${1:-}" = -R ]; then
  for p in $P; do git apply -R "$p"; done
  echo "overlay reverted"; exit
fi
for p in $P; do git apply "$p"; done
echo "overlay applied"
