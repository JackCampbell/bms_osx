#!/bin/bash
# In-container half of cc.sh: compile one client TU (path relative to the tree root).
f=$1
b=$(basename "${f%.cpp}")
cd /workspace/src/game/client || exit 1
rm -f "$OBJ/$b.o"
g++-4.8 -m32 -march=i686 -msse -mfpmath=sse -DVPC -DNDEBUG -DGNUC -DPOSIX -DCOMPILER_GCC -D_DLL_EXT=.so -D_LINUX -DLINUX -DPOSIX -D_POSIX -DDLLNAME=client -DBINK_VIDEO -DGL_GLEXT_PROTOTYPES -DDX_TO_GL_ABSTRACTION -DUSE_SDL -DDEV_BUILD -DFRAME_POINTER_OMISSION_DISABLED -DNO_STRING_T -DCLIENT_DLL -DVECTOR -DVERSION_SAFE_STEAM_API_INTERFACES -DPROTECTED_THINGS_ENABLE -Dstrncpy=use_Q_strncpy_instead -D_snprintf=use_Q_snprintf_instead -DUSE_WEBM_FOR_REPLAY -DHL2_CLIENT_DLL -DRAD_TELEMETRY_DISABLED -DNEXT_BOT -DGLOWS_ENABLE -D_EXTERNAL_DLL_EXT=.so -DVPCGAMECAPS=BMS -DPROJECTDIR=/workspace/src/game/client -D_DLL_EXT=.so -DSOURCE1=1 -DVPCGAME=bms -D_LINUX=1 -D_POSIX=1 -DLINUX=1 -DPOSIX=1 -D_GLIBCXX_USE_CXX11_ABI=0 -DVPROF_LEVEL=1 -DGNUC -DNO_HOOK_MALLOC \
  -I/workspace/src/game/client -I/workspace/src/common -I/workspace/src/public -I/workspace/src/public/tier0 -I/workspace/src/public/tier1 -I/workspace/src/thirdparty/SDL2 -I/workspace/src/game/client/generated_proto_bms -I/workspace/src/thirdparty/protobuf-2.6.1/src -I/workspace/src/vgui2/include -I/workspace/src/vgui2/controls -I/workspace/src/game/shared -I/workspace/src/game/client/game_controls -I/workspace/src/thirdparty/sixensesdk/include -I/workspace/src/game/client/hl2 -I/workspace/src/game/client/hl2/elements -I/workspace/src/game/shared/hl2 -I/workspace/src/game/client/bms -I/workspace/src/game/shared/bms \
  -Wall -Wno-invalid-offsetof -Wno-multichar -Wno-overloaded-virtual -Wno-write-strings -Wno-unused-variable -Wno-unused-function -Winvalid-pch -Wswitch -Wno-unknown-pragmas -Wno-unused-parameter -Wno-unused-value -Wno-invalid-offsetof -Wno-float-equal -Wno-reorder -Werror=return-type -fdiagnostics-show-option -Wformat -Wformat-security \
  -fvisibility=hidden -gdwarf-4 -g2 -O2 -fno-strict-aliasing -ffast-math -fno-omit-frame-pointer -ftree-vectorize -fpredictive-commoning -funswitch-loops -pipe -fPIC -finline-functions -fno-tree-vectorize -Usprintf -Ustrncpy -UPROTECTED_THINGS_ENABLE -fvar-tracking-assignments -std=gnu++11 $EXTRA \
  -include /workspace/src/game/client/cbase.h \
  -o "$OBJ/$b.o" -c "/workspace/src/$f" 2>"$OBJ/$b.err"
if [ -s "$OBJ/$b.o" ]; then rm -f "$OBJ/$b.err"; else echo "FAILED $f"; grep -m 15 -E 'error' "$OBJ/$b.err"; fi
