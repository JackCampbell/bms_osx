#!/bin/bash
# Local (never committed) overlay for bms-small-r2: the request patches that bms-headers and
# bms-tier-r2 have not landed yet. Everything else the predecessor lanes overlaid is committed
# on those branches now.
# usage: overlay.sh [-R]     (-R removes the overlay again)
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
REQ=devtools/bytematch/bms/requests
PATCHES=(
  headers-appsystem-tier1         # bms-tier: tier1.h without the primary-app-system flag
  tier-tier23-interfaces          # bms-tier-r2: tier2/tier3 globals live in interfaces.cpp
  dedicated-stringpool            # bms-tier: CStringPool(StringPoolCase_t), int-indexed tree
  vphysics-surfacedata-jump-land  # bms-headers: jump/land step sounds in surfacedata_t
  small-precache-headers          # bms-headers: CS:GO precache / resource access interfaces
  small-utlstringmap              # bms-tier-r2: CS:GO CUtlStringMap
  small-utlsymbol-find            # bms-tier-r2: CS:GO write-locked CUtlSymbolTableMT::Find
  small-gametrace-worldsurfaceindex # bms-headers: CS:GO CGameTrace::worldSurfaceIndex
  small-istudiorender-overridetype  # bms-headers: CS:GO OverrideType_t plus a G-buffer value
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
