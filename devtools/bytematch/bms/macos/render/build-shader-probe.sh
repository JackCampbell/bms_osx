#!/bin/bash
set -euo pipefail
lane=/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-render
donor=/Volumes/Storage/sco/se-anniversary-arm64/build-arm64
flags=(-arch arm64 -g -std=c++11 -w -DOSX -D_OSX -DPOSIX -D_POSIX -DPLATFORM_POSIX -DGNUC -DPLATFORM_64BITS -DNO_HOOK_MALLOC -DNDEBUG -Ipublic -Ipublic/tier0 -Ipublic/tier1 -Icommon -Itogl/linuxwin)
xcrun clang++ "${flags[@]}" -DDX_TO_GL_ABSTRACTION -DUSE_SDL=1 -DTOGL_DLL_EXPORT -I/opt/homebrew/include/SDL2 -c togl/linuxwin/dx9asmtogl2.cpp -o "$lane/translator-arm64.o"
for name in utlstring utlbuffer; do
  xcrun clang++ "${flags[@]}" -c "tier1/$name.cpp" -o "$lane/$name-arm64.o"
done
xcrun clang++ "${flags[@]}" devtools/bytematch/bms/macos/render/shaders.cpp \
  "$lane/translator-arm64.o" "$lane/utlstring-arm64.o" "$lane/utlbuffer-arm64.o" \
  "$donor/tier1/libtier1.a" "$donor/togl/libtogl.dylib" "$donor/tier0/libtier0.dylib" \
  -liconv -framework OpenGL -Wl,-rpath,"$donor/tier0" -Wl,-rpath,"$donor/togl" -Wl,-rpath,"$donor/vstdlib" -o "$lane/shaders-arm64"
