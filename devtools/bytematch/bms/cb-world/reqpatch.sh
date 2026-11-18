#!/bin/bash
# Write the local edits to files this lane doesn't own (bms-server, bms-tier, ...) as request patches.
# usage: reqpatch.sh      -> devtools/bytematch/bms/requests/cb-world-<owner>.patch
# Owned: the lane list, headers created next to lane files, devtools/bytematch/bms/cb-world/.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
cd "$TREE"
LIST=${LANE_LIST:-/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-world.txt}
REQ=devtools/bytematch/bms/requests
files=$(git diff --name-only HEAD | grep -vxF -f "$LIST" | grep -v '^devtools/bytematch/bms/' || true)
server=$(echo "$files" | grep -E '^game/(server|shared)/' || true)
tier=$(echo "$files" | grep -E '^(tier0|tier1|mathlib|vstdlib|public/(tier0|tier1|mathlib|vstdlib))/' || true)
headers=$(echo "$files" | grep -E '^(public|common)/' | grep -vE '^public/(tier0|tier1|mathlib|vstdlib)/' || true)
for pair in "server:$server" "tier:$tier" "headers:$headers"; do
  owner=${pair%%:*}; fl=${pair#*:}
  out=$REQ/cb-world-$owner.patch
  if [ -n "$fl" ]; then git diff HEAD -- $fl > "$out"; echo "$out: $(echo $fl | wc -w) files"; else rm -f "$out"; fi
done
