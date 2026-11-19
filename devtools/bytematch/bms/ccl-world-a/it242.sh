#!/bin/bash
# TU 242 iteration: compile, then EXACT or the differing-line count of each function.
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.." || exit 1
ERRLINES=30 "$HERE/cc.sh" game/client/bms/init_0242.cpp
cd "$HERE" && ../../.venv-bms/bin/python diffsum.py ../../../../game/client/obj_ccl/init_0242.o \
  '_GLOBAL__sub_I' 0x2091f0 'CDecalTrailC2' 0x3ddd30 'CDecalTrail4Init' 0x3ddd50 'CDecalTrail5Break' 0x3ddfa0 \
  'ImpactDecal' 0x3ddfb0 'DrawDecalTrails' 0x3de080 'AddTrace' 0x3de0e0 \
  '^_ZN29CTraceFilterWorldAndPropsOnly15ShouldHitEntity' 0x3e0810 '^_ZNK29CTraceFilterWorldAndPropsOnly12GetTraceType' 0x3e0820 \
  '^_ZN21C_EnvDecalTrailSystem10ShouldDraw' 0x3e0830 '^_ZThn4_N21C_EnvDecalTrailSystem10ShouldDraw' 0x3e0840 \
  '^_ZN21C_EnvDecalTrailSystem11ClientThink' 0x3e0850 '^_ZThn12_N21C_EnvDecalTrailSystem11ClientThink' 0x3e0900 \
  'CUtlVectorIP21C_EnvDecalTrailSystem.*D[12]Ev' 0x3e0910 '^_ZN21C_EnvDecalTrailSystemD1' 0x3e0980 \
  '^_ZN21C_EnvDecalTrailSystemD0' 0x3e0ad0 'DrawTrail' 0x3e0c20 'CUtlVectorI12TrailPoint_t.*D[12]Ev' 0x3e16d0 \
  'CUtlMemoryIP21C_EnvDecalTrailSystem.*Grow' 0x3e1740 'CUtlMemoryI12TrailPoint_t.*Grow' 0x3e1800 \
  'InsertBefore' 0x3e18c0
