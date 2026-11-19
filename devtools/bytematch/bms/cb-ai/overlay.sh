#!/bin/bash
# Apply (or with -r remove) the uncommitted header overlay this lane measures against:
# other lanes' pending request patches plus this lane's own.
#   requests/server-r2-*.patch  (bms-server-r2's pending requests to other lanes)
#   requests/cb-ai-*.patch      (this lane's requests to bms-headers-r2 and bms-server-r2)
# The overlay paths belong to other lanes: never commit them from this branch.
set -euo pipefail
shopt -s nullglob
cd "$(dirname "$0")/../../../.."
PATHS="public common game/server game/shared"
if [ "${1:-}" = "-r" ]; then
  # everything the overlay touched: other lanes' files, including ones under bms/ that aren't this lane's TUs
  git diff --name-only HEAD -- $PATHS | { grep -vxF -f devtools/bytematch/bms/cb-ai/files.txt || true; } \
    | { grep -vE '^game/(server|shared)/bms/.*\.h$' || true; } | xargs -r git checkout HEAD --
  # other lanes' headers under bms/ that the request patches modify
  for p in devtools/bytematch/bms/requests/server-r2-*.patch devtools/bytematch/bms/requests/cb-ai-*.patch; do
    awk '/^\+\+\+ b\//{sub(/^\+\+\+ b\//, ""); print}' "$p"
  done | sort -u | { grep -vxF -f devtools/bytematch/bms/cb-ai/files.txt || true; } | while read -r f; do
    if git ls-files --error-unmatch "$f" >/dev/null 2>&1 && ! git diff --quiet HEAD -- "$f"; then git checkout HEAD -- "$f"; fi
  done
  # files the request patches create (untracked here)
  for p in devtools/bytematch/bms/requests/server-r2-*.patch devtools/bytematch/bms/requests/cb-ai-*.patch; do
    awk '/^--- \/dev\/null/{getline; sub(/^\+\+\+ b\//, ""); print}' "$p"
  done | while read -r f; do
    if [ -f "$f" ] && ! git ls-files --error-unmatch "$f" >/dev/null 2>&1; then rm -f "$f"; fi
  done
  exit 0
fi
for p in devtools/bytematch/bms/requests/server-r2-*.patch devtools/bytematch/bms/requests/cb-ai-*.patch; do
  if git apply -R --check "$p" 2>/dev/null; then
    echo "landed: $p"
  elif ! git apply --whitespace=nowarn "$p" 2>/dev/null; then
    echo "SKIPPED (does not apply, partly landed?): $p"
  fi
done
git status --short -- $PATHS | wc -l | xargs echo "overlay files:"
