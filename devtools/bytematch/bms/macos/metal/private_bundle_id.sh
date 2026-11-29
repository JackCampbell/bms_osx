#!/bin/bash
# Test stages only: give a stage's bms_osx its own bundle identifier, so Apple's per-app Metal and GL
# shader caches of test runs never land in the user's Black Mesa cache (com.crowbarcollective.blackmesa).
# The identifier is patched in place in the embedded Info.plist (same length) and the executable is
# re-signed with get-task-allow for lldb. usage: private_bundle_id.sh <stage> <3-char-suffix>
set -euo pipefail
stage=$1; suffix=$2
[ ${#suffix} -eq 3 ] || { echo "suffix must be 3 characters" >&2; exit 1; }
here=$(cd "$(dirname "$0")" && pwd)
tmp="$stage/bms_osx.tmp"
python3 - "$stage/bms_osx" "$tmp" "$suffix" <<'PY'
import sys
src, dst, suffix = sys.argv[1:]
old = b"<string>com.crowbarcollective.blackmesa</string>"
new = ("<string>com.crowbarcollective.bmsmtl" + suffix + "</string>").encode()
assert len(new) == len(old)
data = open(src, "rb").read()
if new not in data:
    assert data.count(old) == 1, "expected one Info.plist bundle identifier"
    data = data.replace(old, new)
open(dst, "wb").write(data)
PY
chmod 755 "$tmp"
cat > "$stage/.debug-entitlements.plist" <<'PL'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>com.apple.security.get-task-allow</key><true/>
<key>com.apple.security.cs.disable-library-validation</key><true/>
<key>com.apple.security.cs.allow-dyld-environment-variables</key><true/>
</dict></plist>
PL
codesign --force --sign - --entitlements "$stage/.debug-entitlements.plist" "$tmp" 2>/dev/null
rm -f "$stage/bms_osx"; mv "$tmp" "$stage/bms_osx"
otool -s __TEXT __info_plist -v "$stage/bms_osx" | grep -o "com.crowbarcollective[a-z0-9.]*"
