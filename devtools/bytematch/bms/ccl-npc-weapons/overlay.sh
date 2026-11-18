#!/bin/bash
# Apply (default) or revert (-r) the pending request patches this lane measures with
# (overlay.txt: paths relative to devtools/bytematch/bms/requests/ or absolute).
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
cd "$TREE" || exit 1
for p in $(cat "$HERE/overlay.txt"); do
  case $p in /*) f=$p;; *) f=devtools/bytematch/bms/requests/$p;; esac
  if [ "$1" = -r ]; then
    git apply -R --check "$f" 2>/dev/null && git apply -R "$f" && echo "reverted $p"
  else
    git apply --check "$f" 2>/dev/null && git apply "$f" && echo "applied $p"
  fi
done
