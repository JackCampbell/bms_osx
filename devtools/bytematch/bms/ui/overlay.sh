#!/bin/bash
# Overlay other lanes' committed changes to shared code (uncommitted), so the UI numbers are
# measured against the headers/tier state that will be merged. Nothing here is committed on
# bms-ui: commit with `git add` limited to the lane's paths.
#
# usage: overlay.sh        restore the shared paths to HEAD, then apply the lanes' current heads
#                          and the request patches; heads go to obj_logs/overlay/heads.txt
#        overlay.sh -R     only restore the shared paths to HEAD
# Env: BASE (default 240f87d5), LANES (default "bms-tier bms-headers"; a file changed by an
#      earlier lane keeps that lane's version), REQ (request patches applied last).
cd "$(dirname "$0")/../../../.."
BASE=${BASE:-240f87d5}
LANES=${LANES:-bms-tier bms-headers}
SHARED="public common tier0 tier1 tier2 tier3 vstdlib mathlib interfaces bitmap"
OUT=obj_logs/overlay
HDR=/Users/yashsingh/.t3/worktrees/source-engine/t3-7a104848-27f8a4d60af9cf74/devtools/bytematch/bms/requests
TIER=/Users/yashsingh/.t3/worktrees/source-engine/t3-658af726-3f376917fb5cb7c9/devtools/bytematch/bms/requests
MATSYS=/Users/yashsingh/.t3/worktrees/source-engine/t3-c8df438f-f6c430df5649d189/devtools/bytematch/bms/requests
REQ=${REQ:-$HDR/headers-appsystem-tier1.patch $TIER/tier-icvar-cvar-linkage.patch
  $MATSYS/matsys-bitmap.patch $MATSYS/matsys-headers.patch
  $(ls devtools/bytematch/bms/requests/ui-*.patch 2>/dev/null)}
mkdir -p $OUT

git diff --name-only HEAD -- $SHARED | xargs -r git checkout -q HEAD --
git clean -fdq -- $SHARED
[ "${1:-}" = -R ] && { echo "restored $SHARED"; exit 0; }

: > $OUT/heads.txt
taken=()
for l in $LANES; do
  ex=(); for f in "${taken[@]}"; do ex+=(":!$f"); done
  git diff "$BASE" "$l" -- $SHARED ':!devtools' "${ex[@]}" > "$OUT/$l.patch"
  taken+=($(git diff --name-only "$BASE" "$l" -- $SHARED))
  echo "$l $(git rev-parse --short "$l")" >> $OUT/heads.txt
  git apply --whitespace=nowarn "$OUT/$l.patch" && echo "applied $l $(git rev-parse --short "$l")" \
    || echo "FAILED $l"
done
for p in $REQ; do
  git apply --whitespace=nowarn "$p" && echo "applied $p" || echo "FAILED $p"
  echo "req $p" >> $OUT/heads.txt
done
