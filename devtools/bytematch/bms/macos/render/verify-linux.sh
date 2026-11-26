#!/bin/bash
# Rebuild the Linux translation units changed by the Darwin port and compare ELF objects.
set -euo pipefail
root=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
work=/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-render
out=${OUT:-$work}
[ "$out" = "$work" ] || { echo "OUT must be $work" >&2; exit 1; }
reference=${work%/*}/int12/objs
image=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
vpc=${work%/*}/build/vpc/vpc_linux_leak
mkdir -p "$out/linux"
[ -d "$out/objs" ] || cp -c -R "$reference" "$out/objs"

docker run -i --rm --cpus 2 --platform linux/amd64 --name "bms-m1-render-linux-$$" \
    -v "$root:/workspace/src" -v "$out:/out" -v "$reference:/reference:ro" \
    -v "$vpc:/vpc_linux:ro" \
    -v "$root/devtools/bytematch/bms/linux/fake_cpuinfo:/proc/cpuinfo:ro" \
    "$image" bash -s <<'BUILD'
set -euo pipefail
cd /workspace/src
/vpc_linux /linux32 /nop4 +togl +appframework +shaderapidx9 +materialsystem /mksln bms_render_lane > /out/linux/vpc.log 2>&1 || test -s bms_render_lane.mak
/vpc_linux /linux32 /dedicated /nop4 +materialsystem /mksln bms_render_lane_srv >> /out/linux/vpc.log 2>&1 || test -s bms_render_lane_srv.mak
rm -f bms_render_lane.mak bms_render_lane_srv.mak

compare_project() {
    local project=$1 makefile=$2 name=$3
    shift 3
    cd "/workspace/src/$project"
    local variant=
    if [[ "$name" = *_srv ]]; then variant=_srv; fi
    local baseline="/reference/${project//\//_}_obj_int3-i3$variant"
    local clone="/out/objs/${project//\//_}_obj_int3-i3$variant"
    local target obj extra
    extra="-fPIC -finline-functions -fno-tree-vectorize"
    case "$name" in
        appframework|materialsystem*) extra="$extra -I/workspace/src/thirdparty/SDL2" ;;
    esac
    local targets=()
    for obj; do
        target="$clone/$obj.o"
        rm -f "$target"
        targets+=("$target")
    done
    make -f "$makefile" -j2 CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
        CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr \
        OBJ_DIR="$clone" ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' \
        BASE_CXXFLAGS=-std=gnu++11 GCC_ExtraCompilerFlags="$extra" \
        "${targets[@]}" > "/out/linux/$name.log" 2>&1
    for obj; do
        objcopy --strip-debug "$baseline/$obj.o" "/out/linux/$name-$obj.reference.o"
        objcopy --strip-debug "$clone/$obj.o" "/out/linux/$name-$obj.rebuilt.o"
        if cmp -s "/out/linux/$name-$obj.reference.o" "/out/linux/$name-$obj.rebuilt.o"; then
            printf '%s/%s identical after removing debug sections\n' "$name" "$obj"
        else
            printf '%s/%s differs after removing debug sections\n' "$name" "$obj"
            objdump -dr "/out/linux/$name-$obj.reference.o" | tail -n +3 > "/out/linux/$name-$obj.reference.asm"
            objdump -dr "/out/linux/$name-$obj.rebuilt.o" | tail -n +3 > "/out/linux/$name-$obj.rebuilt.asm"
            diff -u "/out/linux/$name-$obj.reference.asm" "/out/linux/$name-$obj.rebuilt.asm" || true
        fi
    done
}

compare_project togl togl_linux32.mak togl cglmprogram cglmtex dx9asmtogl2 dxabstract glentrypoints glmgr
compare_project appframework appframework_linux32.mak appframework sdlmgr
compare_project materialsystem/shaderapidx9 shaderapidx9_linux32.mak shaderapidx9 shaderapidx8 shaderdevicedx8 vertexshaderdx8
compare_project materialsystem materialsystem_linux32.mak materialsystem CMaterialSubRect cmaterial cmatrendercontext ctexture ctexturecompositor materialsystem_global occlusionquerymgr pch_materialsystem texturemanager
compare_project materialsystem materialsystem_linux32_srv.mak materialsystem_srv CMaterialSubRect cmaterial cmatrendercontext ctexture ctexturecompositor materialsystem_global occlusionquerymgr pch_materialsystem texturemanager
BUILD
