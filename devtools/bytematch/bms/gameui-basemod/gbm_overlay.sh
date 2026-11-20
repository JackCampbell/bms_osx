#!/bin/bash
# Lane overlay: bms-ui-r2's overlay (overlay_r2.sh), then this lane's request patches
# (requests/gbm-*.patch). Patched headers keep the timestamp of a sibling header so make does not
# rebuild everything (the patches change access specifiers only).
# usage: gbm_overlay.sh        apply      gbm_overlay.sh -R     restore the shared paths to HEAD
cd "$(dirname "$0")/../../../.."
devtools/bytematch/bms/ui/overlay_r2.sh "$@" || exit 1
[ "${1:-}" = -R ] && exit 0
for p in devtools/bytematch/bms/requests/gbm-*.patch; do
  [ -f "$p" ] || continue
  git apply -R --check "$p" 2>/dev/null && { echo "in tree $p"; continue; }
  files=$(git apply --numstat "$p" | awk '{print $3}')
  git apply --whitespace=nowarn "$p" && echo "applied $p" || echo "FAILED $p"
  for f in $files; do touch -r "$(dirname "$f")/$(ls "$(dirname "$f")" | grep -v "$(basename "$f")" | head -1)" "$f"; done
done
