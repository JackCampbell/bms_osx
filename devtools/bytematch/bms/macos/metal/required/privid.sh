#!/bin/bash
# privid.sh <stage> <3 chars>: give the stage's bms_osx the private bundle id com.crowbarcollective.bmsmtl<3 chars>
# (replacing whatever 31-byte com.crowbarcollective id it has), re-signed with the same entitlements; prints the id.
set -euo pipefail
stage=$1; suf=$2; [ ${#suf} -eq 3 ]
exe=$stage/bms_osx
cur=$(otool -s __TEXT __info_plist -v "$exe" | grep -o "com\.crowbarcollective\.[a-z0-9]*" | head -1)
new=com.crowbarcollective.bmsmtl$suf
[ ${#cur} -eq ${#new} ] || { echo "length mismatch: $cur" >&2; exit 1; }
ent=$stage/.rq-ent.plist
codesign -d --entitlements - --xml "$exe" > "$ent" 2>/dev/null || true
python3 - "$exe" "$exe.tmp" "$cur" "$new" <<'PY'
import sys
src, dst, cur, new = sys.argv[1:]
d = open(src, "rb").read()
assert d.count(f"<string>{cur}</string>".encode()) == 1
open(dst, "wb").write(d.replace(f"<string>{cur}</string>".encode(), f"<string>{new}</string>".encode()))
PY
chmod 755 "$exe.tmp"
if [ -s "$ent" ]; then codesign --force --sign - --options runtime --identifier "$new" --entitlements "$ent" "$exe.tmp" 2>/dev/null
else codesign --force --sign - --options runtime --identifier "$new" "$exe.tmp" 2>/dev/null; fi
rm -f "$exe"; mv "$exe.tmp" "$exe"
otool -s __TEXT __info_plist -v "$exe" | grep -o "com\.crowbarcollective\.[a-z0-9]*"
codesign -dv "$exe" 2>&1 | grep Identifier
