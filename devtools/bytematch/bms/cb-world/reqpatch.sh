#!/bin/bash
# Write this lane's local edits to files it doesn't own as request patches.
# usage: reqpatch.sh      -> devtools/bytematch/bms/requests/cb-world-<owner>.patch
# The baseline is HEAD plus the other lanes' pending request patches this lane measures with
# (bms-server-r2's requests/server-r2-*.patch, applied by server/overlay.sh, the other Crowbar lanes'
# requests/cb-*.patch and $OVERLAY/*.patch),
# so the patches hold only this lane's own edits.
# Owned (never exported): the lane list, new untracked files, devtools/bytematch/bms/.
# New files meant for other lanes are marked intent-to-add (git add -N) so they are exported.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
cd "$TREE"
LIST=${LANE_LIST:-/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-world.txt}
OVERLAY=${OVERLAY:-/Volumes/Storage/sco/bms-survey/cb-world-scratch/overlay/active}
REQ=devtools/bytematch/bms/requests
idx=$(mktemp)
GIT_INDEX_FILE=$idx git read-tree HEAD
for p in "$REQ"/server-r2-*.patch "$REQ"/cb-*.patch "$OVERLAY"/*.patch; do
  [ -s "$p" ] || continue
  case "$p" in "$REQ"/cb-world-*) continue ;; esac
  GIT_INDEX_FILE=$idx git apply --cached --whitespace=nowarn "$p" 2>/dev/null || echo "skipped (already in HEAD or stale): $p" >&2
done
base=$(GIT_INDEX_FILE=$idx git write-tree)
rm -f "$idx"
files=$(git diff --name-only "$base" | while read f; do [ -f "$f" ] && git ls-files --error-unmatch "$f" >/dev/null 2>&1 && ! git diff --quiet HEAD -- "$f" && echo "$f"; done \
  | grep -vxF -f "$LIST" | grep -v '^devtools/bytematch/bms/' || true)
# files next to another Crowbar lane's sources go to that lane (crowbar-server-<lane>.txt)
BRIEFS=$(dirname "$LIST")
crowbar_owner() {
  local base=${1%.*}
  for b in "$BRIEFS"/crowbar-server-*.txt; do
    if grep -qxF "$base.cpp" "$b"; then basename "$b" .txt | sed 's/^crowbar-server-//'; return 0; fi
  done
  return 0
}
owners=$(mktemp)
server=""
for f in $files; do
  case "$f" in
    game/server/*|game/shared/*)
      o=$(crowbar_owner "$f")
      [ "$o" = "$(basename "$LIST" .txt | sed 's/^crowbar-server-//')" ] && continue
      if [ -n "$o" ]; then echo "$o $f" >> "$owners"; else server="$server $f"; fi ;;
  esac
done
tier=$(echo "$files" | grep -E '^(tier0|tier1|mathlib|vstdlib|public/(tier0|tier1|mathlib|vstdlib))/' || true)
headers=$(echo "$files" | grep -E '^(public|common)/' | grep -vE '^public/(tier0|tier1|mathlib|vstdlib)/' || true)
for o in $(cut -d' ' -f1 "$owners" | sort -u); do
  fl=$(awk -v o="$o" '$1 == o { print $2 }' "$owners")
  out=$REQ/cb-world-$o.patch
  git diff "$base" -- $fl > "$out"; echo "$out: $(echo $fl | wc -w) files"
done
rm -f "$owners"
for pair in "server:$server" "tier:$tier" "headers:$headers"; do
  owner=${pair%%:*}; fl=${pair#*:}
  out=$REQ/cb-world-$owner.patch
  if [ -n "$fl" ]; then git diff "$base" -- $fl > "$out"; echo "$out: $(echo $fl | wc -w) files"; else rm -f "$out"; fi
done
