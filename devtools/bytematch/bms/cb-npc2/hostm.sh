#!/bin/bash
# Host (ai_behaviortreehost.h) experiments: write the tree header's diff to a request patch, then run tu.sh.
# The round-4..6 bodies patch has landed in bms-cb-ai-r3 and is in overlay-skip.txt, so tu.sh measures
# the edited tree header as it is; restore the header with git checkout before committing.
# usage: [PATCH=name.patch] hostm.sh [tu.sh args]   (default: -v npc_xen_grunt npc_xontroller)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
PATCH=${PATCH:-cb-npc2-cb-ai-behaviortreehost-r9.patch}
git -C "$TREE" diff game/server/bms/ai_behaviortreehost.h > "$HERE/../requests/$PATCH"
[ -s "$HERE/../requests/$PATCH" ] || rm -f "$HERE/../requests/$PATCH"
[ $# = 0 ] && set -- -v npc_xen_grunt npc_xontroller
"$HERE/tu.sh" "$@"
