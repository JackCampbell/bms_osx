#!/bin/bash
# Export other lanes' pending header changes into obj_logs/npc2/overlay-lanes/ for tu.sh.
# usage: sync_overlay.sh [branch ...]     (default: bms-headers-r2)
# Only headers under public/ and common/ touched by the branch's non-merge commits that HEAD lacks are taken;
# this lane's overlay-patches and request patches win over these. EXCLUDE: paths to skip
# (default: headers whose new slots the server tree doesn't implement yet).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
OUT=$TREE/obj_logs/npc2/overlay-lanes
rm -rf "$OUT"; mkdir -p "$OUT"
cd "$TREE"
branches=("$@"); [ ${#branches[@]} = 0 ] && branches=(bms-headers-r2)
for b in "${branches[@]}"; do
  git log --no-merges --format= --name-only --diff-filter=AM "HEAD..$b" -- 'public/*.h' 'common/*.h' | sort -u | grep -vxF -f <(printf '%s\n' ${EXCLUDE:-public/engine/ICollideable.h public/iclientrenderable.h}) | while read -r f; do
    mkdir -p "$OUT/$(dirname "$f")"
    git show "$b:$f" > "$OUT/$f"
    echo "$b $f"
  done
done
