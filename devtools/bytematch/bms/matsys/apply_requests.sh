#!/bin/bash
# Apply the header changes this lane is measured with (owned by other lanes) to the work tree.
# bms-libs' CS:GO IAppSystem patches come from that branch until the coordinator merges them.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.."
for p in libs-iappsystem.patch libs-tier1-appsystem.patch libs-tier1-convar.patch; do
  if [ -f devtools/bytematch/bms/requests/$p ]; then cat devtools/bytematch/bms/requests/$p
  else git show bms-libs:devtools/bytematch/bms/requests/$p; fi | sed -n '/^diff/,$p' | git apply
done
# bms-tier commits (until merged): no RAD Telemetry on Linux; TF2-era utlrbtree.h + signed IsIdxValid
git show 23142700 -- public/tier0/vprof_telemetry.h | git apply
git show 322a22b4 -- public/tier1/utlrbtree.h public/tier1/utlmemory.h | git apply
git apply devtools/bytematch/bms/requests/matsys-headers.patch devtools/bytematch/bms/requests/matsys-bitmap.patch
