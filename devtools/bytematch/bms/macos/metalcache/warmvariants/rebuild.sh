#!/bin/bash
# Lane bms-r11-warmvariants: rebuild every Linux i386 TU that includes togl/linuxwin/glmgr.h (from the int20 .P files).
set -uo pipefail
export TMPDIR=/out/scratch; mkdir -p $TMPDIR
source /workspace/src/devtools/bytematch/bms/linux/image_env.sh
g++-4.8 --version | head -1
build() { # dir makefile objdir objs...
  local dir=$1 mak=$2 obj=$3; shift 3
  mkdir -p /out/objs/$obj
  ( cd /workspace/src/$dir && make -f /workspace/src/$dir/$mak -j2 CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
     CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=/out/objs/$obj \
     ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' BASE_CXXFLAGS=-std=gnu++11 \
     GCC_ExtraCompilerFlags='-fPIC -finline-functions -fno-tree-vectorize' \
     $(for o in "$@"; do printf '/out/objs/%s/%s.o ' $obj $o; done) ) || echo "FAILED $obj"
}
build togl togl_linux32.mak togl_obj_int3-i3 cglmquery glentrypoints cglmprogram cglmfbo cglmbuffer cglmtex dx9asmtogl2 dxabstract glmgr glmgrbasics
build materialsystem/shaderapidx9 shaderapidx9_linux32.mak materialsystem_shaderapidx9_obj_int3-i3 colorformatdx8 meshdx8 shaderapidx8 shaderdevicebase shaderdevicedx8 hardwareconfig texturedx8 TransitionTable vertexdecl winutils shadershadowdx8 shaderapibase vertexshaderdx8
build appframework appframework_linux32.mak appframework_obj_int3-i3 posixapp sdlmgr
build appframework appframework_linux32_srv.mak appframework_obj_int3-i3_srv posixapp
build materialsystem materialsystem_linux32.mak materialsystem_obj_int3-i3 cmatrendercontext
build materialsystem materialsystem_linux32_srv.mak materialsystem_obj_int3-i3_srv cmatrendercontext
build materialsystem/stdshaders stdshader_dx9_linux32.mak materialsystem_stdshaders_obj_int3-i3_stdshader_dx9 cloak_dx9_helper
build tier2 tier2_linux32.mak tier2_obj_int3-i3 renderutils
build tier2 tier2_linux32_srv.mak tier2_obj_int3-i3_srv renderutils
find /out/objs -name '*.o' | wc -l
