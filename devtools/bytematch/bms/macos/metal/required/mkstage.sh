#!/bin/bash
# mkstage.sh <name> <3-char id> <before|after>: a private stage cloned from base30 (int30's game with the user's cfgs and
# saves, no tometal caches). after: this lane's libtometal. Private bundle id (checked); its Metal cache removed.
set -euo pipefail
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-required
S=$L/$1; id=$2
pgrep -f "$S/bms_osx" >/dev/null && { echo "a game of $S is running" >&2; exit 1; }
rm -rf "$S"; cp -c -R $L/base30 "$S"
if [ "$3" = after ]; then
  rm -f "$S/bin/libtometal.dylib"; cp $L/darwin-arm64/game/bin/libtometal.dylib "$S/bin/"; codesign --force --sign - "$S/bin/libtometal.dylib" 2>/dev/null
fi
bash $L/privid.sh "$S" "$id" >/dev/null
otool -s __TEXT __info_plist -v "$S/bms_osx" | grep -q "com.crowbarcollective.bmsmtl$id" || { echo "bundle id not private" >&2; exit 1; }
cache=$(getconf DARWIN_USER_CACHE_DIR)com.crowbarcollective.bmsmtl$id
rm -rf "$cache"; [ -e "$cache" ] && { echo "cache $cache still there" >&2; exit 1; }
echo "stage $S ($3) ready, bundle id com.crowbarcollective.bmsmtl$id, libtometal $(shasum $S/bin/libtometal.dylib | cut -c1-12)"
