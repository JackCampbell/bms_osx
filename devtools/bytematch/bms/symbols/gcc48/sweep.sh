#!/bin/bash
# Flag sweep: compile one TU under many arch/tune/opt variants (scout g++-4.8), objects to <out>/<variant>/.
# usage: sweep.sh <tree-root> <relpath.cpp> <out-dir> "<extra defs/incs>"
TREE=$1; SRC=$2; OUT=$3; EXTRA=$4
IMG=registry.gitlab.steamos.cloud/steamrt/scout/sdk:latest
mkdir -p "$OUT"
DEFS="-DVPROF_LEVEL=1 -DGNUC -DNO_HOOK_MALLOC -DNO_MALLOC_OVERRIDE -DNDEBUG -D_LINUX -DLINUX -D_POSIX -DPOSIX -DCOMPILER_GCC -D_DLL_EXT=.so -D_EXTERNAL_DLL_EXT=.so -DDX_TO_GL_ABSTRACTION -DGL_GLEXT_PROTOTYPES -DUSE_SDL -DVPCGAMECAPS=VALVE -DSOURCE1=1 -DRAD_TELEMETRY_DISABLED -DVPC -D_LIB -DTIER1_STATIC_LIB"
INC="-I/workspace/src/public -I/workspace/src/public/tier0 -I/workspace/src/public/tier1 -I/workspace/src/common -I/workspace/src/public/mathlib -I/workspace/src/tier1"
OPTB="-fno-strict-aliasing -ffast-math -fno-omit-frame-pointer -ftree-vectorize -fpredictive-commoning -funswitch-loops -fPIC -fvisibility=hidden"
docker run --rm --platform linux/amd64 -v "$TREE":/workspace/src:ro -v "$OUT":/out $IMG bash -c "
cd /workspace/src
v() { name=\$1; shift; mkdir -p /out/\$name; g++-4.8 -m32 \$@ $DEFS $INC $EXTRA -w -pipe -std=gnu++0x -fpermissive -Usprintf -Ustrncpy -UPROTECTED_THINGS_ENABLE -c /workspace/src/$SRC -o /out/\$name/x.o || echo FAIL \$name; }
v p3_generic -march=pentium3 -mtune=generic -mfpmath=sse -O2 $OPTB &
v p3 -march=pentium3 -mfpmath=sse -O2 $OPTB &
v i686_sse1 -march=i686 -msse -mfpmath=sse -O2 $OPTB &
v i686_sse1_generic -march=i686 -mtune=generic -msse -mfpmath=sse -O2 $OPTB &
v p3_core2 -march=pentium3 -mtune=core2 -mfpmath=sse -O2 $OPTB &
v p4_nosse2 -march=pentium4 -mno-sse2 -mfpmath=sse -O2 $OPTB &
v p4_nosse2_generic -march=pentium4 -mtune=generic -mno-sse2 -mfpmath=sse -O2 $OPTB &
v p3_generic_nofinite -march=pentium3 -mtune=generic -mfpmath=sse -O2 $OPTB -fno-finite-math-only &
v p3_generic_dnpc -march=pentium3 -mtune=generic -mfpmath=sse -O2 $OPTB -fno-delete-null-pointer-checks &
v i686_sse1_generic_nofp -march=i686 -mtune=generic -msse -mfpmath=sse -O2 $OPTB -fomit-frame-pointer -fno-omit-frame-pointer &
wait
"
