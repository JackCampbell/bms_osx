#!/bin/bash
# Round 2 overlay: bms-headers and bms-tier-r2 are merged, so only the request patches that are
# still outstanding are applied (uncommitted). Commit with `git add` limited to the lane's paths.
#
# usage: overlay_r2.sh        restore the shared paths to HEAD, then apply $REQ
#        overlay_r2.sh -R     only restore the shared paths to HEAD
# Env: REQ (patches, applied in order; ones already in HEAD are skipped), STEAM152=1 regenerates the Steamworks 1.52 headers (bms-engine-r2's
#      steamworks152.py into public/steam). Applied steps are listed in obj_logs/overlay/heads.txt.
cd "$(dirname "$0")/../../../.."
SHARED="public common tier0 tier1 tier2 tier3 vstdlib mathlib interfaces bitmap"
OUT=obj_logs/overlay
MATSYS=/Users/yashsingh/.t3/worktrees/source-engine/t3-c8df438f-f6c430df5649d189/devtools/bytematch/bms/requests
REQ=${REQ:-devtools/bytematch/bms/requests/headers-appsystem-tier1.patch
  $MATSYS/matsys-bitmap.patch
  $(ls devtools/bytematch/bms/requests/ui-*.patch devtools/bytematch/bms/ui/overlay/*.patch 2>/dev/null)}
mkdir -p $OUT

git diff --name-only HEAD -- $SHARED | xargs -r git checkout -q HEAD --
git clean -fdq -- $SHARED
[ "${1:-}" = -R ] && { echo "restored $SHARED"; exit 0; }

echo "HEAD $(git rev-parse --short HEAD)" > $OUT/heads.txt
if [ "${STEAM152:-0}" = 1 ]; then
  git show bms-engine-r2:devtools/bytematch/bms/engine/steamworks152.py > $OUT/steamworks152.py
  python3 $OUT/steamworks152.py --out public/steam && echo "steamworks 1.52 headers (bms-engine-r2 $(git rev-parse --short bms-engine-r2))"
  echo "steam152 bms-engine-r2 $(git rev-parse --short bms-engine-r2)" >> $OUT/heads.txt
fi
for p in $REQ; do
  git apply -R --check "$p" 2>/dev/null && { echo "in tree $p"; continue; }
  git apply --whitespace=nowarn "$p" && echo "applied $p" || echo "FAILED $p"
  echo "req $p" >> $OUT/heads.txt
done
