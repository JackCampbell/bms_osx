#!/bin/bash
# Apply (default) or revert (-r) this lane's pending request patches to other lanes' files.
# The metric in commit messages is measured with the overlay applied.
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
cd "$TREE" || exit 1
for p in $(cat "$HERE/overlay.txt"); do
  if [ "$1" = -r ]; then
    git apply -R --check "devtools/bytematch/bms/requests/$p" 2>/dev/null && git apply -R "devtools/bytematch/bms/requests/$p" && echo "reverted $p"
  else
    git apply --check "devtools/bytematch/bms/requests/$p" 2>/dev/null && git apply "devtools/bytematch/bms/requests/$p" && echo "applied $p"
  fi
done
