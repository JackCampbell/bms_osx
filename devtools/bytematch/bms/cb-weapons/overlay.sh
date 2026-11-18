#!/bin/bash
# Files outside the lane that are changed in the working tree only (never committed here).
# overlay.txt lists them: <path> TAB <origin>. Origins starting with "cb-weapons request" are
# this lane's requests; their diffs go to devtools/bytematch/bms/requests/cb-weapons-<name>.patch.
# usage: overlay.sh status | patches
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
cd "$TREE"
case "${1:-status}" in
status)
  while IFS=$'\t' read -r f why; do
    if git diff --quiet HEAD -- "$f"; then st=clean; else st=modified; fi
    printf '%-60s %-9s %s\n' "$f" "$st" "$why"
  done < "$HERE/overlay.txt" ;;
patches)
  while IFS=$'\t' read -r f why; do
    case "$why" in "cb-weapons request"*) ;; *) continue ;; esac
    name=$(basename "$f" | sed 's/\.[^.]*$//')
    git diff HEAD -- "$f" > "devtools/bytematch/bms/requests/cb-weapons-$name.patch"
    echo "requests/cb-weapons-$name.patch"
  done < "$HERE/overlay.txt" ;;
esac
