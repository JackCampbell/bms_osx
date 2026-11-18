#!/bin/bash
# Files outside the lane that are changed in the working tree only (never committed here).
# overlay.txt lists them: <path> TAB <origin>. Origins of the form "cb-weapons request <name>: ..."
# are this lane's requests; the diffs of all files with the same <name> go to
# devtools/bytematch/bms/requests/cb-weapons-<name>.patch.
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
  for name in $(awk -F'\t' '$2 ~ /^cb-weapons request [A-Za-z0-9_-]+:/ { split($2, w, /[ :]/); print w[3] }' "$HERE/overlay.txt" | sort -u); do
    files=$(awk -F'\t' -v n="cb-weapons request $name:" 'index($2, n) == 1 { print $1 }' "$HERE/overlay.txt")
    git diff HEAD -- $files > "devtools/bytematch/bms/requests/cb-weapons-$name.patch"
    echo "requests/cb-weapons-$name.patch"
  done ;;
esac
