#!/bin/bash
# Apply (uncommitted) the shared-header request patches the npc1 metric is measured with:
# this lane's requests plus bms-cb-ai's inline NamesMatch (retail inlines the wildcard FClassnameIs).
# Patches that have already landed upstream are skipped.
# Other lanes' committed header work comes in by merging bms-headers, bms-tier-r2, bms-server-r2.
# usage: overlay.sh [--reverse]
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.."
R=${1:+-R}
for p in devtools/bytematch/bms/requests/cb-npc1-*.patch devtools/bytematch/bms/requests/cb-ai-namesmatch-inline.patch; do
	[ -f "$p" ] || continue
	if [ -z "$R" ] && git apply -R --check "$p" 2>/dev/null; then continue; fi
	if [ -n "$R" ] && git apply --check "$p" 2>/dev/null; then continue; fi
	git apply $R --whitespace=nowarn "$p" 2>/dev/null || echo "overlay: skipping $p (does not apply; landed in another form?)"
done
