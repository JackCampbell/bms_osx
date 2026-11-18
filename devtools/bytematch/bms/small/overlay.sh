#!/bin/bash
# Local (never committed) overlay for bms-small-r2: the request patches not yet in bms-xengine
# (integration 1 landed the rest).
# usage: overlay.sh [-R]     (-R removes the overlay again)
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
REQ=devtools/bytematch/bms/requests
PATCHES=(
  small-gametrace-worldsurfaceindex # bms-headers: CS:GO CGameTrace::worldSurfaceIndex
  small-istudiorender-overridetype  # bms-headers: CS:GO OverrideType_t plus a G-buffer value
  tier-appsystemgroup             # bms-tier-r3 for bms-headers: CS:GO IAppSystemGroup (GetCurrentStage)
  small-vtx-vertex-int            # bms-headers: BMS VTX Vertex_t (int origMeshVertID) and OriginalVertex_t
)
for p in "${PATCHES[@]}"; do
  if [ "${1:-}" = -R ]; then
    git apply -R --check "$REQ/$p.patch" 2>/dev/null && git apply -R "$REQ/$p.patch" && echo "removed $p"
  elif git apply --check "$REQ/$p.patch" 2>/dev/null; then
    git apply "$REQ/$p.patch" && echo "applied $p"
  else
    echo "skip $p (already applied or conflicts)"
  fi
done
