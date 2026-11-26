#!/bin/bash
# Rebuild the Linux TUs this lane edited and compare ELF objects to int12.
set -euo pipefail
root=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
work=/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-ui
out=${OUT:-$work}
[ "$out" = "$work" ] || { echo "OUT must be $work" >&2; exit 1; }
reference=${work%/*}/int12/objs
image=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
vpc=${work%/*}/build/vpc/vpc_linux_leak
B=/Volumes/Expansion/mac-ports/blackmesa-work
mkdir -p "$out/linux" "$out/objs"
for d in \
  vgui2_src_obj_int3-i3 \
  vgui2_vgui_controls_obj_int3-i3 \
  vgui2_vgui_surfacelib_obj_int3-i3 \
  vguimatsurface_obj_int3-i3 \
  gameui_obj_int3-i3 \
  inputsystem_obj_int3-i3 \
  serverbrowser_obj_int3-i3 \
  blackmesaui_obj_int3-i3
do
  [ -d "$out/objs/$d" ] || cp -c -R "$reference/$d" "$out/objs/$d"
done

docker run -i --rm --cpus 2 --platform linux/amd64 --name "bms-m1-ui-linux-$$" \
    -v "$root:/workspace/src" -v "$out:/out" -v "$reference:/reference:ro" \
    -v "$vpc:/vpc_linux:ro" \
    -v "$root/devtools/bytematch/bms/linux/fake_cpuinfo:/proc/cpuinfo:ro" \
    -v "$root/devtools/bytematch/bms/linux/image_env.sh:/image_env.sh:ro" \
    -e BMS_UI_INPUTS=/bms-ui \
    -v "$B/int12/inputs:/bms-ui:ro" \
    -v "$B/ui-r2/qt-5.9.9:/bms-ui/qt:ro" \
    -v "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/thirdparty/qt-5.9.x-linux-x86-g++-32/lib:/bms-ui/qt-lib:ro" \
    "$image" bash -s <<'BUILD'
set -euo pipefail
. /image_env.sh
cd /workspace/src
/vpc_linux /linux32 /nop4 +vgui_dll +vgui_controls +vgui_surfacelib +vguimatsurface +gameui +inputsystem +serverbrowser /mksln bms_ui_lane > /out/linux/vpc.log 2>&1 || test -s bms_ui_lane.mak
rm -f bms_ui_lane.mak
cp blackmesaui/linux.mak.in blackmesaui/BlackMesaUI_linux32.mak

compare_project() {
    local project=$1 makefile=$2 name=$3
    shift 3
    cd "/workspace/src/$project"
    local baseline="/reference/${project//\//_}_obj_int3-i3"
    local clone="/out/objs/${project//\//_}_obj_int3-i3"
    local extra="-fPIC -finline-functions -fno-tree-vectorize"
    local targets=()
    local obj
    for obj; do
        rm -f "$clone/$obj.o"
        targets+=("$clone/$obj.o")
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
            diff -u "/out/linux/$name-$obj.reference.asm" "/out/linux/$name-$obj.rebuilt.asm" | head -80 || true
        fi
    done
}

compare_project vgui2/src vgui_dll_linux32.mak vgui2 vgui system_posix
compare_project vgui2/vgui_controls vgui_controls_linux32.mak vgui_controls TextImage RichText
compare_project vgui2/vgui_surfacelib vgui_surfacelib_linux32.mak vgui_surfacelib BitmapFont FontManager linuxfont
compare_project vguimatsurface vguimatsurface_linux32.mak vguimatsurface Cursor MatSystemSurface TextureDictionary
compare_project gameui GameUI_linux32.mak gameui GameUI_Interface LoadSaveGame
compare_project inputsystem inputsystem_linux32.mak inputsystem inputsystem
compare_project serverbrowser ServerBrowser_linux32.mak serverbrowser CustomGames

cd /workspace/src/blackmesaui
clone=/out/objs/blackmesaui_obj_int3-i3
baseline=/reference/blackmesaui_obj_int3-i3
for obj in BlackMesaUIEngineClient BlackMesaUIInstance BlackMesaUINetworkAccessManager BlackMesaUIRenderer; do
    rm -f "$clone/$obj.o"
done
make -f BlackMesaUI_linux32.mak -j2 BMS_MAK=BlackMesaUI_linux32.mak \
    CXX=g++-4.8 CCACHE= OBJ_DIR="$clone" \
    "$clone/BlackMesaUIEngineClient.o" \
    "$clone/BlackMesaUIInstance.o" \
    "$clone/BlackMesaUINetworkAccessManager.o" \
    "$clone/BlackMesaUIRenderer.o" > /out/linux/blackmesaui.log 2>&1
for obj in BlackMesaUIEngineClient BlackMesaUIInstance BlackMesaUINetworkAccessManager BlackMesaUIRenderer; do
    objcopy --strip-debug "$baseline/$obj.o" "/out/linux/blackmesaui-$obj.reference.o"
    objcopy --strip-debug "$clone/$obj.o" "/out/linux/blackmesaui-$obj.rebuilt.o"
    if cmp -s "/out/linux/blackmesaui-$obj.reference.o" "/out/linux/blackmesaui-$obj.rebuilt.o"; then
        printf 'blackmesaui/%s identical after removing debug sections\n' "$obj"
    else
        printf 'blackmesaui/%s differs after removing debug sections\n' "$obj"
        objdump -dr "/out/linux/blackmesaui-$obj.reference.o" | tail -n +3 > "/out/linux/blackmesaui-$obj.reference.asm"
        objdump -dr "/out/linux/blackmesaui-$obj.rebuilt.o" | tail -n +3 > "/out/linux/blackmesaui-$obj.rebuilt.asm"
        diff -u "/out/linux/blackmesaui-$obj.reference.asm" "/out/linux/blackmesaui-$obj.rebuilt.asm" | head -80 || true
    fi
done
BUILD
