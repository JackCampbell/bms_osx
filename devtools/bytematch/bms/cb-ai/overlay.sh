#!/bin/bash
# Apply (or with -r remove) the uncommitted header overlay this lane measures against:
# other lanes' header work that integration will bring in, plus this lane's request patches.
#   bms-headers  public/const.h  (MAX_EDICT_BITS 12; the rest of its public/ changes needs
#                server framework work that bms-server hasn't done yet)
#   bms-tier-r2  public/tier1/utlrbtree.h utlmemory.h (CS:GO CUtlRBTree, CUtlMemory)
#   requests/cb-ai-*.patch (this lane's requests to bms-headers, bms-tier and bms-server)
# The overlay paths belong to other lanes: never commit them from this branch.
set -euo pipefail
cd "$(dirname "$0")/../../../.."
PATHS="public common game/server/NextBot/NextBot.h"
if [ "${1:-}" = "-r" ]; then
  git checkout HEAD -- $PATHS
  git status --short -- $PATHS | awk '$1=="??"{print $2}' | xargs -r rm -rf
  exit 0
fi
git diff HEAD...bms-headers -- public/const.h | git apply --whitespace=nowarn
git checkout bms-tier-r2 -- public/tier1/utlrbtree.h public/tier1/utlmemory.h
git reset -q -- public/tier1/utlrbtree.h public/tier1/utlmemory.h
for p in devtools/bytematch/bms/requests/cb-ai-*.patch; do git apply --whitespace=nowarn "$p"; done
git status --short -- $PATHS | wc -l | xargs echo "overlay files:"
