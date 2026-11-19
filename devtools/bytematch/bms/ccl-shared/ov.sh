#!/bin/bash
# Apply (on) or remove (off) the lane's local overlays: the request patches in overlay.txt.
# Run "ov.sh off" before staging files that an overlay touches, "ov.sh on" after committing.
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
R=$TREE/devtools/bytematch/bms/requests
cd "$TREE" || exit 1
grep -v '^#' "$HERE/overlay.txt" | while read -r p; do
  [ -n "$p" ] || continue
  case "$1" in
    on)  git apply --check "$R/$p" 2>/dev/null && git apply "$R/$p" && echo "on  $p" ;;
    off) git apply -R --check "$R/$p" 2>/dev/null && git apply -R "$R/$p" && echo "off $p" ;;
    *) echo "usage: ov.sh on|off"; exit 1 ;;
  esac
done
