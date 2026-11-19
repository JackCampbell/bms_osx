#!/bin/bash
# TU 210 iteration: compile, then EXACT or the differing-line count of each function still open.
# usage: it210.sh [-n] [sym-regex ...]   (-n: skip the compile; regexes: only those functions)
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.." || exit 1
if [ "${1:-}" = -n ]; then shift; else ERRLINES=30 "$HERE/cc.sh" game/client/bms/c_bms_player.cpp; fi
set -- "${@:-.}"
pairs=(
  'GetLocalOrObservedPlayerv' 0x3ae900 'GetLocalOrObservedOrChasedPlayerv' 0x3ae980
  'GetLocalPlayerIfObserved' 0x3aea10 'IsLocalPlayerEntity' 0x3aeaa0
  'UpdateUnderwaterEffect' 0x3aee10 'TraceAttack' 0x3af290 'GetRepresentativeRagdoll' 0x3af6c0
  'UpdateFlashlightEffects' 0x3af8c0 'TestMove' 0x3b0150 'AvoidPlayers' 0x3b1130
  'GetRagdollEyePosition' 0x3b21a0 'C_BlackMesaPlayer14ShadowCastTypeEv' 0x3b29a0 'UpdateAutoAimView' 0x3b2b80
  'UpdateCharacterFlexes' 0x3b3080 'CC_RandomizeCharacterFlexes' 0x3b3780
  'PerformClientSideObstacleAvoidance' 0x3b3c60 'ApplyCharacterPreset' 0x3b52c0
  'ClientPlayerRespawn' 0x3b5950 'BuildTransformations' 0x3b6170
  'C_BlackMesaRagdoll13OnDataChanged' 0x3b65c0 'GetCharacterFlexIndex' 0x3b82d0
)
args=()
for ((i = 0; i < ${#pairs[@]}; i += 2)); do
  for want in "$@"; do
    if [[ ${pairs[i]} =~ $want ]]; then args+=("${pairs[i]}" "${pairs[i+1]}"); break; fi
  done
done
cd "$HERE" && ../../.venv-bms/bin/python diffsum.py ../../../../game/client/obj_ccl/c_bms_player.o "${args[@]}"
