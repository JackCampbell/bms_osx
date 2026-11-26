#!/bin/bash
# Compile the two modified TUs with the int12 release makefiles and compare the
# ELF objects. The scratch tree must already contain the generated makefiles.
set -euo pipefail
out=/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-build
base=${out%/*}/int12
src=$(cd "$(dirname "$0")/../../../../.." && pwd)
vpc="$out/vpc-src"
proof="$out/linux-proof"
image=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0

mkdir -p "$proof/objs"
for pair in launcher_main: dedicated_main:_srv; do
    project=${pair%:*}
    suffix=${pair#*:}
    objdir="${project}_obj_int3-i3$suffix"
    if [[ ! -d "$proof/objs/$objdir" ]]; then
        cp -c -R "$base/objs/$objdir" "$proof/objs/$objdir"
    fi
    cp "$src/$project/main.cpp" "$vpc/$project/main.cpp"
    rm -f "$proof/objs/$objdir/main.o"
done

docker run --rm -i --platform linux/amd64 --cpus 2 --name "bms-m1-build-linux-proof-$$" \
    -v "$vpc:/workspace/src:ro" -v "$proof:/proof" -v "$base/objs:/reference:ro" \
    -v "$src/devtools/bytematch/bms/linux/tu_flags.mk:/tu_flags.mk:ro" \
    "$image" bash -se <<'DOCKER'
for pair in launcher_main: dedicated_main:_srv; do
    project=${pair%:*}
    suffix=${pair#*:}
    cd "/workspace/src/$project"
    objdir="/proof/objs/${project}_obj_int3-i3$suffix"
    mak="${project}_linux32$suffix.mak"
    make -f "$mak" -f /tu_flags.mk -j2 CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
        BMS_MAK="$mak" CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr \
        OBJ_DIR="$objdir" ARCH_FLAGS="-m32 -march=i686 -msse -mfpmath=sse" BASE_CXXFLAGS="-std=gnu++11" \
        GCC_ExtraCompilerFlags="-fPIC -finline-functions -fno-tree-vectorize" "$objdir/main.o"
    ref="/reference/${objdir##*/}/main.o"
    objcopy --strip-debug "$ref" "/proof/$project-reference.o"
    objcopy --strip-debug "$objdir/main.o" "/proof/$project-rebuilt.o"
    cmp "/proof/$project-reference.o" "/proof/$project-rebuilt.o"
    nm --defined-only "/proof/$project-rebuilt.o"
    echo "$project: ELF objects match after stripping debug information"
done
DOCKER
