#!/bin/bash
# Local (never committed) overlay for bms-small-r2: the request patches not yet in bms-xengine
# (integration 1 landed the rest).
# usage: overlay.sh [-R]     (-R removes the overlay again)
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
REQ=devtools/bytematch/bms/requests
PATCHES=(
  small-vpklib-crypto              # coordinator/bms-build: common/crypto.cpp in vpklib (unowned path)
  small-gpu-xog-godray             # bms-headers-r2: GPU_XogState_t layout, GPU_GodRayState_t ctor
  small-vtx-two-vertex-formats     # bms-headers-r2: per-strip-group VTX vertex layout (flag 0x10)
)
for p in "${PATCHES[@]+"${PATCHES[@]}"}"; do
  if [ "${1:-}" = -R ]; then
    git apply -R --check "$REQ/$p.patch" 2>/dev/null && git apply -R "$REQ/$p.patch" && echo "removed $p"
  elif git apply --check "$REQ/$p.patch" 2>/dev/null; then
    git apply "$REQ/$p.patch" && echo "applied $p"
  else
    echo "skip $p (already applied or conflicts)"
  fi
done
