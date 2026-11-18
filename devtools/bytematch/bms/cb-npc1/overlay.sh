#!/bin/bash
# Apply (uncommitted) the shared-header changes the npc1 metric is measured with:
# other lanes' committed header work plus this lane's request patches.
# usage: overlay.sh [--reverse]
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.."
R=${1:+-R}
{
	# bms-headers: MAX_EDICT_BITS 12 (bb918d77), CS:GO Ray_t and IEngineTrace
	git show bb918d77 -- public/const.h
	git diff HEAD bms-headers -- public/cmodel.h public/engine/IEngineTrace.h
	# bms-tier-r2: Black Mesa ConVar (5cda2acc)
	git diff HEAD bms-tier-r2 -- public/tier1/convar.h public/tier1/iconvar.h
} | git apply $R --whitespace=nowarn
for p in devtools/bytematch/bms/requests/cb-npc1-*.patch; do
	git apply $R --whitespace=nowarn "$p"
done
