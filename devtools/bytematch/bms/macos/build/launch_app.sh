#!/bin/bash
# Background launch of Black Mesa.app. Never use open(1). Injects the no-focus shim.
# usage: launch_app.sh <Black Mesa.app> <content-dir> [game arguments...]
set -euo pipefail
if [[ $# -lt 2 ]]; then
    echo "usage: $0 <Black Mesa.app> <content-dir> [game arguments...]" >&2
    exit 2
fi
app=$1
content=$2
shift 2
macos=$app/Contents/MacOS
shim=/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/libnofocus.dylib
[[ -x "$macos/bms_osx" ]] || { echo "missing $macos/bms_osx" >&2; exit 1; }
[[ -f "$content/bms/gameinfo.txt" ]] || { echo "missing $content/bms/gameinfo.txt" >&2; exit 1; }
echo 480 > "$content/steam_appid.txt"

unset DYLD_LIBRARY_PATH DYLD_FRAMEWORK_PATH || true
export DYLD_INSERT_LIBRARIES=$shim
export QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1
export SDL_MAC_BACKGROUND_APP=1
export SDL_WINDOW_ACTIVATE_WHEN_RAISED=0
export SDL_WINDOW_ACTIVATE_WHEN_SHOWN=0
export SteamAppId=480 SteamGameId=480
ulimit -n 2048
cd "$macos"
exec "$macos/Black Mesa" -contentdir "$content" -game "$content/bms" \
    -windowed -w 1280 -h 720 -x 1700 -y 1050 -novid -nosound -nojoy -nobreakpad -condebug "$@"
