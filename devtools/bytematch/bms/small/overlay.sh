#!/bin/bash
# Local (never committed) overlay for bms-small-r2: the request patches not yet in bms-xengine
# (integration 1 landed the rest).
# usage: overlay.sh [-R]     (-R removes the overlay again)
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
REQ=devtools/bytematch/bms/requests
PATCHES=(
  # none: every bms-small-r2 request landed (bms-headers-r2 9f02e13e+, bms-tier-r3 7261e496, bms-xengine d3b3a46c)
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
