#!/bin/bash
# Refresh requests/cb-npc2-cb-ai-behaviortreehost-bodies.patch from the edited tree header, then run tu.sh.
# usage: hostm.sh [tu.sh args]   (default: -v npc_xen_grunt)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
git -C "$TREE" diff game/server/bms/ai_behaviortreehost.h > "$HERE/../requests/cb-npc2-cb-ai-behaviortreehost-bodies.patch"
[ $# = 0 ] && set -- -v npc_xen_grunt
"$HERE/tu.sh" "$@"
