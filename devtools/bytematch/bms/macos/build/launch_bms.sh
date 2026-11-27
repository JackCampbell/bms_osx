#!/bin/bash
# Background test launch of a Valve-style stage. Never use open(1).
# SIP strips DYLD_* when execing /bin/bash via a shebang, so this script
# (already running) injects the no-focus shim and then execs bms_osx with
# the same DYLD_LIBRARY_PATH retail bms.sh sets on Darwin. qt.conf supplies
# Qt plugin and QML paths. Steam app 480 only. Never pass cl_cloud_settings.
# usage: launch_bms.sh <game-root> [game arguments...]
set -euo pipefail
if [[ $# -lt 1 ]]; then
    echo "usage: $0 <game-root> [game arguments...]" >&2
    exit 2
fi
root=$1
shift
shim=/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/libnofocus.dylib
[[ -x "$root/bms_osx" ]] || { echo "missing $root/bms_osx" >&2; exit 1; }
[[ -f "$root/bms/gameinfo.txt" ]] || { echo "missing $root/bms/gameinfo.txt" >&2; exit 1; }
echo 480 > "$root/steam_appid.txt"

unset DYLD_FRAMEWORK_PATH QT_QPA_PLATFORM_PLUGIN_PATH QT_PLUGIN_PATH QML2_IMPORT_PATH || true
export DYLD_LIBRARY_PATH="$root/bin${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
export DYLD_INSERT_LIBRARIES=$shim
export QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1
export SDL_MAC_BACKGROUND_APP=1
export SDL_WINDOW_ACTIVATE_WHEN_RAISED=0
export SDL_WINDOW_ACTIVATE_WHEN_SHOWN=0
export SteamAppId=480 SteamGameId=480
if [[ -f "$root/fonts.conf" && -z "${FONTCONFIG_FILE:-}" ]]; then
    export FONTCONFIG_FILE=$root/fonts.conf
fi
if [[ -z "${SSL_CERT_FILE:-}" && -f /etc/ssl/cert.pem ]]; then
    export SSL_CERT_FILE=/etc/ssl/cert.pem
fi
if [[ -f "$root/pathmatch.inf" ]]; then
    export ENABLE_PATHMATCH=1
fi
ulimit -n 2048
cd "$root"
exec "$root/bms_osx" -game "$root/bms" -windowed -w 1280 -h 720 -x 1700 -y 1050 \
    -novid -nosound -nojoy -nobreakpad -condebug "$@"
