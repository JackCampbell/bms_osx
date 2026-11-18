#!/bin/bash
# Apply (or with -R remove) this lane's request patches to the working tree; they change other
# lanes' files and must not be committed here. See ../requests/ccl-world-b.md.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
cd "$TREE"
# ccl-world-b-client.patch is in bms-client-r2 since e9c152e8.
for p in shared headers ivrenderview; do
  git apply ${1:-} "devtools/bytematch/bms/requests/ccl-world-b-$p.patch"
done
