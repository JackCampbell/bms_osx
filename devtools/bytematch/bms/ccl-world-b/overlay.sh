#!/bin/bash
# Apply (or with -R remove) this lane's request patches to the working tree; they change other
# lanes' files and must not be committed here. See ../requests/ccl-world-b.md.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
cd "$TREE"
# Landed upstream: -client (bms-client-r2 e9c152e8), -headers and -ivrenderview (bms-headers-r2 8c1b3b93, 7431dab3).
for p in shared ivdebugoverlay; do
  git apply ${1:-} "devtools/bytematch/bms/requests/ccl-world-b-$p.patch"
done
