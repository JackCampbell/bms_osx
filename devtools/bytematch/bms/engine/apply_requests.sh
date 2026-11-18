#!/bin/bash
# Apply (or with -R, revert) this lane's request patches to the working tree, so builds see the
# public/common header changes the engine numbers were measured with. Patches already applied
# are skipped. The patches are not committed to the owning lanes' paths here.
cd "$(dirname "$0")/../../../.."
R=${1:-}
for p in devtools/bytematch/bms/requests/engine-*.patch; do
  if [ "$R" = -R ]; then
    git apply -R --check "$p" 2>/dev/null && git apply -R "$p" && echo "reverted $p"
  elif git apply --check "$p" 2>/dev/null; then
    git apply "$p" && echo "applied $p"
  else
    git apply -R --check "$p" 2>/dev/null && echo "already applied $p" || echo "CONFLICT $p"
  fi
done
