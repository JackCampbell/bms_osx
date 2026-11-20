#!/bin/bash
# Recompile TU 305 and print the open CHudMultiplayer functions' diff counts.
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
PY=$TREE/devtools/bytematch/.venv-bms/bin/python
cd "$TREE" && "$HERE/cc.sh" game/client/bms/init_0305.cpp || exit 1
"$PY" "$HERE/diffsum.py" game/client/obj_ccl/init_0305.o \
  CHudMultiplayer10ShouldDraw 0x44c3c0 CHudMultiplayer12GetTimerText 0x44c610 \
  CHudMultiplayer13GetStatusText 0x44c810 CHudMultiplayer10DrawDigits 0x44ce10 \
  CHudMultiplayer9DrawPlace 0x44d220 CHudMultiplayer9DrawScore 0x44d420 \
  CHudMultiplayer13DrawTeamScore 0x44dd80 CHudMultiplayer15DrawPlayerScore 0x44df50 \
  CHudMultiplayer9PaintCoopEv 0x44eb30
