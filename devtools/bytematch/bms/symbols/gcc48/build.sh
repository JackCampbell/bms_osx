#!/bin/bash
# Compile anchor objects with Steam Runtime scout g++-4.8 (the compiler named in Black Mesa's .comment).
# usage: build.sh <tree-root> <jobs.txt> <out-dir> [variant]
# The tree is mounted read-only at /workspace/src (Black Mesa's build path); objects go to <out-dir>.
set -e
TREE=$1; JOBS=$2; OUT=$3; VARIANT=${4:-base}
IMG=registry.gitlab.steamos.cloud/steamrt/scout/sdk:latest
mkdir -p "$OUT"
cp "$JOBS" "$OUT/jobs.txt"
case $VARIANT in
  base) OPT="-O2 -fno-strict-aliasing -ffast-math -fno-omit-frame-pointer -ftree-vectorize -fpredictive-commoning -funswitch-loops -fPIC" ;;
  nopic) OPT="-O2 -fno-strict-aliasing -ffast-math -fno-omit-frame-pointer -ftree-vectorize -fpredictive-commoning -funswitch-loops" ;;
  nofinite) OPT="-O2 -fno-strict-aliasing -ffast-math -fno-finite-math-only -fno-omit-frame-pointer -ftree-vectorize -fpredictive-commoning -funswitch-loops -fPIC" ;;
  o2plain) OPT="-O2 -fno-strict-aliasing -fno-omit-frame-pointer -fPIC" ;;
  *) echo "unknown variant"; exit 1 ;;
esac
DEFS="-DVPROF_LEVEL=1 -DGNUC -DNO_HOOK_MALLOC -DNO_MALLOC_OVERRIDE -DNDEBUG -D_LINUX -DLINUX -D_POSIX -DPOSIX -DCOMPILER_GCC \
 -D_DLL_EXT=.so -D_EXTERNAL_DLL_EXT=.so -DDX_TO_GL_ABSTRACTION -DGL_GLEXT_PROTOTYPES -DUSE_SDL -DVPCGAMECAPS=VALVE -DSOURCE1=1 \
 -DRAD_TELEMETRY_DISABLED -DVPC -DFRAME_POINTER_OMISSION_DISABLED"
CXXFLAGS="-m32 -march=pentium3 -mtune=generic -mfpmath=sse $DEFS -w -fvisibility=hidden $OPT -pipe -Usprintf -Ustrncpy -UPROTECTED_THINGS_ENABLE -fpermissive"
docker run --rm --platform linux/amd64 -v "$TREE":/workspace/src:ro -v "$OUT":/out -e CXXFLAGS="$CXXFLAGS" $IMG bash -c '
cd /workspace/src
compile() {
  IFS=$'"'"'\t'"'"' read -r out src extra <<< "$1"
  mkdir -p "/out/$(dirname "$out")"
  case "$src" in *.c) C="gcc-4.8 $CXXFLAGS -std=gnu99";; *) C="g++-4.8 $CXXFLAGS -std=gnu++0x";; esac
  $C $extra -c "/workspace/src/$src" -o "/out/$out" 2> "/out/$out.err" && rm -f "/out/$out.err" || echo "FAIL $src"
}
export -f compile
cat /out/jobs.txt | tr "\n" "\0" | xargs -0 -P 10 -I{} bash -c "compile \"{}\"" | sort > /out/failures.txt
echo "objects: $(find /out -name "*.o" | wc -l)  failures: $(wc -l < /out/failures.txt)"
'
