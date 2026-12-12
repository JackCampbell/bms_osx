#!/bin/bash
# Shared by the Steam Play tool and direct launches.
GAMEROOT="$(cd "$(dirname "$0")" && pwd)" || exit 1
cd "$GAMEROOT" || exit 1

# macOS drops DYLD_* variables when Steam starts /bin/bash (a protected binary), so Steam also passes its overlay
# as STEAM_DYLD_INSERT_LIBRARIES; Valve's hl2.sh does the same.
libs="$GAMEROOT/bin"
if [ "${1-}" = --offline ]; then
    shift
    if [ ! -f "$libs/offline/libsteam_api.dylib" ]; then
        echo "Offline Steam emulator missing. Run install-macos.py again." >&2
        exit 1
    fi
    libs="$libs/offline:$libs"
    unset BMS_STEAMSTUB_UGC STEAM_DYLD_INSERT_LIBRARIES
    export SteamAppId=362890 SteamGameId=362890
elif [ -n "$STEAM_DYLD_INSERT_LIBRARIES" ] && [ -z "$DYLD_INSERT_LIBRARIES" ]; then
	export DYLD_INSERT_LIBRARIES="$STEAM_DYLD_INSERT_LIBRARIES"
fi
export DYLD_LIBRARY_PATH="$libs${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
export FONTCONFIG_FILE="${FONTCONFIG_FILE:-$GAMEROOT/fonts.conf}"
export SSL_CERT_FILE="${SSL_CERT_FILE:-/etc/ssl/cert.pem}"
# Steam sets the app ID when it launches the game; started by hand, the game still runs as Black Mesa.
export SteamAppId="${SteamAppId:-362890}"
ulimit -n 2048

has_game=false
for option in "$@"; do
    if [ "$option" = -game ]; then
        has_game=true
        break
    fi
done
if ! "$has_game"; then
    set -- -game bms "$@"
fi

LOGS="$HOME/Library/Logs/Black Mesa"
mkdir -p "$LOGS" || exit 1
LOG="$LOGS/play-$(date +%m%d-%H%M%S)-$$.log"
echo "Black Mesa log: $LOG"

STATUS=42
while [ $STATUS -eq 42 ]; do
	"$GAMEROOT/bms_osx" "$@" >> "$LOG" 2>&1
	STATUS=$?
done
exit $STATUS
