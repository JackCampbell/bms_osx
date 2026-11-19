#!/bin/bash
# TU 240 iteration: compile, then EXACT or the differing-line count of each function still open.
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.." || exit 1
ERRLINES=30 "$HERE/cc.sh" game/client/bms/init_0240_cl_dbg_music_tracks.cpp
cd "$HERE" && ../../.venv-bms/bin/python diffsum.py ../../../../game/client/obj_ccl/init_0240_cl_dbg_music_tracks.o \
  'CMusicTrackOperator6IsDone' 0x3d8a50 'CMusicTrackOperatorC2EP' 0x3d8c20 'FadeOutC2' 0x3d8cb0 \
  'ComputeTimeToNextMeasure' 0x3d8e00 'FadeOut6Update' 0x3d8f80 'PitchUp6Update' 0x3d9110 \
  'StopTrack' 0x3d92b0 'RequestPlay' 0x3d97c0 'RequestFade' 0x3d9b90 'RequestStopSound' 0x3d9fc0 \
  'PlayTrack' 0x3da3d0 'RestoreTrack' 0x3da8c0 'FadeOutTrack' 0x3daef0 'ProcessRequests' 0x3db320 \
  'Manager6Update' 0x3db720 'RegisterTrack' 0x3dbb40 'CUtlQueue.*Insert' 0x3dc370 \
  'ActiveMusicTrack_t.*InsertBefore' 0x3dc520 'NewNode' 0x3dcdd0 '6InsertERKS4_' 0x3dd4b0
