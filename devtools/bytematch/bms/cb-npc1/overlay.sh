#!/bin/bash
# Apply (uncommitted) the shared-header request patches the npc1 metric is measured with:
# this lane's requests plus bms-cb-ai's inline NamesMatch (retail inlines the wildcard FClassnameIs).
# Other lanes' committed header work comes in by merging bms-headers, bms-tier-r2, bms-server-r2.
# usage: overlay.sh [--reverse]
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.."
R=${1:+-R}
for p in devtools/bytematch/bms/requests/cb-npc1-*.patch devtools/bytematch/bms/requests/cb-ai-namesmatch-inline.patch; do
	git apply $R --whitespace=nowarn "$p"
done
