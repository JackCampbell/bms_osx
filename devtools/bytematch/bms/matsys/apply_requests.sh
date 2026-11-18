#!/bin/bash
# Apply the header changes this lane is measured with (owned by other lanes) to the work tree.
# bms-libs' CS:GO IAppSystem patches come from that branch until the coordinator merges them.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.."
for p in libs-iappsystem.patch libs-tier1-appsystem.patch; do
  if [ -f devtools/bytematch/bms/requests/$p ]; then cat devtools/bytematch/bms/requests/$p
  else git show bms-libs:devtools/bytematch/bms/requests/$p; fi | git apply
done
git show 23142700 -- public/tier0/vprof_telemetry.h | git apply   # bms-tier: no RAD Telemetry on Linux
git apply devtools/bytematch/bms/requests/matsys-headers.patch devtools/bytematch/bms/requests/matsys-bitmap.patch \
  devtools/bytematch/bms/requests/matsys-tier-utlrbtree.patch
