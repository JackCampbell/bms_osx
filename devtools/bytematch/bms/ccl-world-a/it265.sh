#!/bin/bash
# TU 265 iteration: compile, then EXACT or the differing-line count of each function still open.
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.." || exit 1
ERRLINES=30 "$HERE/cc.sh" game/client/bms/init_0265_r_occlusion_tracker_enabled.cpp
cd "$HERE" && ../../.venv-bms/bin/python diffsum.py ../../../../game/client/obj_ccl/init_0265_r_occlusion_tracker_enabled.o \
  'BeginView' 0x3efb80 'HashFNV1a' 0x3efed0 'UpdateQuery' 0x3eff10 'GetEntry' 0x3f0840 'LevelInit' 0x3f0c80 \
  'EndView' 0x3f1660 'IsBoxVisible' 0x3f1b90
