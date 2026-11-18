#!/bin/bash
# Apply (or with -r remove) the uncommitted header overlay this lane measures against:
# other lanes' header work that integration will bring in, plus this lane's request patches.
#   requests/headers-ifaces-server.patch  (bms-headers' server-side follow-up to its merged
#                public/ changes; until bms-server applies it the server doesn't compile)
#   bms-tier-r2  public/tier1/utlrbtree.h utlmemory.h (CS:GO CUtlRBTree, CUtlMemory)
#   requests/cb-ai-*.patch (this lane's requests to bms-headers, bms-tier and bms-server)
# The overlay paths belong to other lanes: never commit them from this branch.
set -euo pipefail
cd "$(dirname "$0")/../../../.."
PATHS="public common game/server game/shared"
if [ "${1:-}" = "-r" ]; then
  git diff --name-only HEAD -- $PATHS | grep -v '/bms/' | xargs -r git checkout HEAD --
  exit 0
fi
git apply --whitespace=nowarn devtools/bytematch/bms/requests/headers-ifaces-server.patch
git checkout bms-tier-r2 -- public/tier1/utlrbtree.h public/tier1/utlmemory.h
git reset -q -- public/tier1/utlrbtree.h public/tier1/utlmemory.h
for p in devtools/bytematch/bms/requests/cb-ai-*.patch; do git apply --whitespace=nowarn "$p"; done
git status --short -- $PATHS | wc -l | xargs echo "overlay files:"
