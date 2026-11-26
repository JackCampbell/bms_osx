#!/bin/bash
# Copy rebuilt Darwin modules and launchers into an existing staged game directory.
#   usage: sync_mac.sh <waf-out-dir> <staged-game-dir>
set -euo pipefail
src=$(cd "$1/game" && pwd) dst=$(cd "$2" && pwd)
[ -x "$dst/run.sh" ] || { echo "$dst is not a staged game" >&2; exit 1; }
cd "$src"
for f in bms_osx srcds_osx bin/*.dylib bms/bin/*.dylib; do
  [ "$f" = bin/libsteam_api.dylib ] && continue
  if ! cmp -s "$f" "$dst/$f"; then
    # A fresh inode, so macOS doesn't keep the old code signature cached.
    rm -f "$dst/$f" && cp -p "$f" "$dst/$f" && echo "updated $f"
  fi
done
