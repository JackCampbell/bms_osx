#!/bin/bash
# Link 24 (bm_playeranimstate, shared file) iteration: compile the client object (and with -s the
# server object too, scc.sh), then EXACT or the differing-line count of each open function against
# client.so and, with -s, server_srv.so.
# usage: it24.sh [-n] [-s] [sym-regex ...]   (-n: skip compiles; regexes: only those functions)
# Env: OBJ (client object dir, default game/client/obj_ccl).
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.." || exit 1
nocc= srv=
while [ $# -gt 0 ]; do
  case "$1" in -n) nocc=1; shift ;; -s) srv=1; shift ;; *) break ;; esac
done
F=game/shared/bms/bm_playeranimstate.cpp
OBJ=${OBJ:-game/client/obj_ccl}
if [ -z "$nocc" ]; then
  ERRLINES=30 OBJ=$OBJ "$HERE/cc.sh" $F &
  [ -n "$srv" ] && OBJ=obj_cwa_srv devtools/bytematch/bms/ccl-shared/scc.sh $F
  wait
fi
set -- "${@:-.}"
pick() {
  eval "arr=(\"\${$1[@]}\")"; out=()
  for ((i = 0; i < ${#arr[@]}; i += 2)); do
    for want in "${@:2}"; do
      if [[ ${arr[i]} =~ $want ]]; then out+=("${arr[i]}" "${arr[i+1]}"); break; fi
    done
  done
}
cli=(
  'HandleJumping' 0x27eda0 'SetupPoseParameters' 0x27f880 'ComputePoseParam_MoveYaw' 0x27fac0
  'ComputePoseParam_AimYaw' 0x27ffe0 'CalcMainActivity' 0x2808b0 'DebugShowAnimStateEi' 0x280c00
  'UpdateInterpolators' 0x281310 'ResetGroundSpeed' 0x2818c0 'ComputeMainSequence' 0x282480
  'AnimState6UpdateEff' 0x282a80 'InterpolateEff' 0x284270 'NoteChanged' 0x285030
)
sv=(
  'HandleJumping' 0x2cb130 'GetCurrentMaxGroundSpeed' 0x2cb4b0 'UpdateInterpolators' 0x2cb990
  'SetupPoseParameters' 0x2cc2a0 'ComputePoseParam_MoveYaw' 0x2cc4e0 'ComputePoseParam_AimYaw' 0x2ccad0
  'CalcMainActivity' 0x2cd4e0 'AnimState6UpdateEff' 0x2ce690 'OnNewModel' 0x2cebc0
)
PY=devtools/bytematch/.venv-bms/bin/python
pick cli "$@"; [ ${#out[@]} -gt 0 ] && (cd "$HERE" && ../../.venv-bms/bin/python diffsum.py ../../../../$OBJ/bm_playeranimstate.o "${out[@]}" | sed 's/^/cl  /')
if [ -n "$srv" ]; then
  pick sv "$@"; [ ${#out[@]} -gt 0 ] && (cd "$HERE" && SRV=1 ../../.venv-bms/bin/python diffsum.py ../../../../game/server/obj_cwa_srv/bm_playeranimstate.o "${out[@]}" | sed 's/^/srv /')
fi
