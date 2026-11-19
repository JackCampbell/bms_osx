#!/bin/bash
# Compile every non-empty TU of the lane list (current names from client_bms.vpc order).
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
cd "$TREE" || exit 1
files=()
while IFS=$'\t' read -r path rest; do
  stub=$(echo "$rest" | sed -E 's/.*stub ([^,]+),.*/\1/')
  for f in "$path" "$stub"; do
    if [ -s "$f" ]; then files+=("$f"); break; fi
  done
done < <(cat /Volumes/Storage/sco/bms-survey/briefs/crowbar-client-npc-weapons.txt "$HERE/weapons.txt")
files+=(game/client/hl2/hud_weaponselection.cpp game/client/bms/hud_itempickup.cpp game/client/bms/hud_chat.cpp game/client/bms/hl2_clientmode.cpp game/client/fx_tracer.cpp game/client/c_stickybolt.cpp game/client/bms/bms_gib_manager_client.cpp game/client/bms/c_npc_xenturret.cpp game/client/bms/te_brassejectmanager.cpp game/client/bms/c_bms_clientragdoll.cpp)
"$HERE/cc.sh" "${files[@]}"
