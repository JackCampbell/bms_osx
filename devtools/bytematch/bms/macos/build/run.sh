#!/bin/bash
# Run from the game root so relative module and gameinfo paths resolve.
set -u
cd "$(dirname "$0")" || exit 1
root=$PWD
qt="$root/bin/thirdparty/qt5"
if [[ $(uname -m) == x86_64 && -d "$qt-x86_64" ]]; then
    qt="$qt-x86_64"
fi
export DYLD_LIBRARY_PATH="$root/bin${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
export DYLD_FRAMEWORK_PATH="$qt/lib${DYLD_FRAMEWORK_PATH:+:$DYLD_FRAMEWORK_PATH}"
export QT_QPA_PLATFORM_PLUGIN_PATH="$qt/plugins/platforms"
export QT_PLUGIN_PATH="$qt/plugins"
export QML2_IMPORT_PATH="$qt/qml"
export SteamAppId=${SteamAppId:-362890}
export SteamGameId=${SteamGameId:-362890}

if [[ -f pathmatch.inf ]]; then
    export ENABLE_PATHMATCH=1
fi
# Packaged trees often omit pathmatch.inf. PathMatchDarwin also auto-enables
# on case-sensitive APFS; set the env here so older dylibs still fold names.
if [[ -z "${ENABLE_PATHMATCH:-}" ]]; then
    vol=$(/bin/df -P . | /usr/bin/awk 'NR==2 { print $1 }')
    if /usr/sbin/diskutil info "$vol" 2>/dev/null | /usr/bin/grep -q 'Case-sensitive'; then
        export ENABLE_PATHMATCH=1
    fi
fi
ulimit -n 2048

exe=${GAMEEXE:-bms_osx}
status=42
while [[ $status -eq 42 ]]; do
    "$root/$exe" -game bms "$@"
    status=$?
done
exit "$status"
