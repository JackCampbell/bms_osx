#!/bin/bash
# Rebuild from committed sources in disposable directories. Never point Wine at the caller's checkout.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
B=devtools/bytematch/bms
revision=$(git rev-parse HEAD)
# The playable client loads server_bms for single-player and listen servers.
# Keep the developer utilities and legacy shader comparison out of this path.
game_main=(tier0 tier1 interfaces vstdlib shaderapiempty launcher_main scenefilecache
    datacache soundemittersystem launcher stdshader_dbg replay vgui2 serverbrowser
    vguimatsurface particles gameui gameui2 vaudio_vorbis engine server_bms client_bms blackmesaui)
game_runtime=(stdshader_dx9 vphysics materialsystem studiorender shaderapidx9 inputsystem
    filesystem_stdio soundsystem vaudio_speex video_services sourcevr)
if [[ ${1:-} == --game-only ]]; then
    if [[ ${2:-} == --plan ]]; then
        printf '%s\n' "${game_main[@]}" "${game_runtime[@]}"
        exit 0
    fi
    export BMS_GAME_DIR
    BMS_GAME_DIR=$(cd "${BMS_GAME_DIR:?Set BMS_GAME_DIR to the Windows Black Mesa folder}" && pwd)
    [[ -f "$BMS_GAME_DIR/bin/steam_api.dll" ]] || { echo "Missing $BMS_GAME_DIR/bin/steam_api.dll" >&2; exit 1; }
fi
D=$(mktemp -d /tmp/bms-raw.XXXXXXXX)
echo "Win32 build directory $D"
echo "Source revision $revision"
template=${BMS_PREFIX_TEMPLATE:-/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix-int12}
export BMS_INT9_PDB="$D/pdb"

prepare_prefix() {
    export BMS_INT9_PREFIX="$D/$1-prefix" BMS_WINEPREFIX="$D/$1-prefix"
    cp -R "$template" "$BMS_INT9_PREFIX"
    grep -Fx '"Graphics"="null"' "$BMS_INT9_PREFIX/user.reg"
    ln -sfn "$D/$1" "$BMS_INT9_PREFIX/drive_c/Jenkins/workspace/bms_win32/src"
}

build_projects() {
    local log=$1
    shift
    python3 -u "$B/win9/build9.py" "$@" 2>&1 | tee "$D/$log.log"
    if grep -E 'rc=-?[1-9]|FAILED|missing (source|object)' "$D/$log.log"; then
        echo "Check $D/$log.log for incomplete projects" >&2
        return 1
    fi
}

# Parse both stages before starting the build. An edit during compilation must
# not change the script offsets used when Bash resumes after the main stage.
run_build() {
    if [[ ${1:-} == --legacy-only ]]; then
        out=$(cd "$2" && pwd)
    else
        if [[ ${1:-} != --game-only ]]; then
            lua=$(cd "$(dirname "${1:?Pass --game-only, a Lua archive or --legacy-only OUT}")" && pwd)/$(basename "$1")
        fi
        out="$D/out"
        export BMS_INT9_OUT="$out"
        mkdir "$D/main"
        git archive "$revision" | tar -xf - -C "$D/main"
        prepare_prefix main
        if [[ $1 == --game-only ]]; then
            (
                cd "$D/main"
                build_projects main --deps-existing -j 1 "${game_main[@]}"
                build_projects runtime --r1 --reuse-deps -j 1 "${game_runtime[@]}"
            )
            echo "Game build outputs at $out/Release"
            return
        fi
        (
            cd "$D/main"
            python3 "$B/win9/build_lua.py" "$lua"
            build_projects main --deps-existing tier0 tier1 interfaces vstdlib unitlib shaderapiempty \
                vvis_launcher vtex_launcher vrad_launcher shadercompile_launcher launcher_main \
                scenefilecache datacache soundemittersystem launcher stdshader_dbg replay vgui2 \
                serverbrowser vguimatsurface hammer_launcher particles dedicated gameui gameui2 \
                vaudio_vorbis engine server_bms client_bms blackmesaui
            sdk=($(PYTHONPATH="$B/win9" python3 -c 'import check_rebuild as c
print(*(x for x in c.SDK if x not in ("vrad_launcher", "shadercompile_launcher")))'))
            build_projects tools --r1 --reuse-deps mathlib_fixed_function stdshader_dx9 vphysics materialsystem studiorender \
                shaderapidx9 inputsystem captioncompiler AdminServer commedit pet vmt "${sdk[@]}" \
                elementviewer filesystem_stdio soundsystem hlfaceposer dmxedit \
                utils/demoinfo/demoinfo.vpc utils/sqlwrapper/sqlwrapper.vpc \
                datamodel/win32/datamodel.vpc dmserializers/win32/dmserializers.vpc
            PYTHONPATH="$B/win9" python3 -c 'import os, check_rebuild as c
c.check_serializer_imports(c.Path(os.environ["BMS_INT9_OUT"]))'
            # Probe the MFC precompiled headers before compiling the full projects.
            mfc=(hammer_dll filesystemopendialog qc_eyes)
            python3 -u "$B/win9/build9.py" --r1 --no-deps --files StdAfx.cpp "${mfc[@]}" \
                2>&1 | tee "$D/mfc.log"
            if ! grep -qE 'rc=-?[1-9]|FAILED' "$D/mfc.log"; then
                build_projects mfc-tools --r1 --reuse-deps "${mfc[@]}"
            fi
            python3 -u "$B/win9/build9.py" --r1 --reuse-deps video_quicktime 2>&1 | tee "$D/quicktime.log"
        )
    fi

    # These shaders predate the removal of the fixed-function shader interfaces.
    export BMS_INT9_OUT="$D/legacy-out"
    mkdir -p "$D/legacy" "$BMS_INT9_OUT/Release"
    git archive 3bf9df6b2785fa6d951086978a3e66f49427166a public materialsystem common tier1 |
        tar -xf - -C "$D/legacy"
    git archive "$revision" vpc_scripts "$B/win" "$B/win2" "$B/win9" tier0 vstdlib interfaces mathlib dx9sdk |
        tar -xf - -C "$D/legacy"
    for lib in tier0 tier1 vstdlib interfaces; do
        mkdir "$BMS_INT9_OUT/Release/$lib"
        cp "$out/Release/$lib/$lib.lib" "$BMS_INT9_OUT/Release/$lib/"
    done
    mkdir "$BMS_INT9_OUT/Release/mathlib"
    cp "$out/Release/mathlib_fixed_function/mathlib.lib" "$BMS_INT9_OUT/Release/mathlib/"
    prepare_prefix legacy
    (
        cd "$D/legacy"
        build_projects legacy --r1 --reuse-deps shaderlib stdshader_dx6 stdshader_dx7 stdshader_dx8
    )
    python3 "$D/legacy/$B/win9/raw_pe.py" --out "$out" --legacy-out "$BMS_INT9_OUT" \
        --unlisted "$D/windows-redistributables.tsv" > "$D/windows-raw.tsv"
}

run_build "$@"
