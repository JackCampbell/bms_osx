#!/bin/bash
# Apply this lane's outstanding request patches (devtools/bytematch/bms/requests/server-r2-*.patch,
# files owned by other lanes) to the working tree, skipping those already applied.
# The server_srv numbers in bms-server-r2 commit messages are measured with these applied.
set -e
cd "$(dirname "$0")/../../../.."
for p in devtools/bytematch/bms/requests/server-r2-*.patch; do
  if git apply --reverse --check "$p" 2>/dev/null; then
    echo "already applied: $p"
  else
    git apply "$p" && echo "applied: $p"
  fi
done
