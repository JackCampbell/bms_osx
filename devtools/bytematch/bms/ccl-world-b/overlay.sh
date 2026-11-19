#!/bin/bash
# Apply (or with -R remove) this lane's request patches to the working tree; they change other
# lanes' files and must not be committed here. See ../requests/ccl-world-b.md.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
cd "$TREE"
# Landed upstream: -client (bms-client-r2 e9c152e8), -headers and -ivrenderview (bms-headers-r2 8c1b3b93, 7431dab3),
# -shared (bms-server-r2), -ivdebugoverlay (bms-headers-r2), -viewrender-csm (bms-client-r2 78ffcb35) and
# -cullmode (bms-headers-r2 d41beb58); -viewsetup, -frustumcache, -viewrender-deferredshadow, -isducked
# and godraystate's header half (bms-client-r2 135b02ee, bms-headers-r2 d05fd332). godraystate now only
# renames the god-ray stdshaders' field accesses to the landed GPU_GodRayState_t names (bms-render-r2).
# -input-steaminit landed in bms-client-r2 5dbaf649.
for p in godraystate; do
  git apply ${1:-} "devtools/bytematch/bms/requests/ccl-world-b-$p.patch"
done
