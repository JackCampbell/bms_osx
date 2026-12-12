#!/bin/bash
# Shared by the Steam Play tool and direct launches.
GAMEROOT="$(cd "$(dirname "$0")" && pwd)" || exit 1
cd "$GAMEROOT" || exit 1

# macOS drops DYLD_* variables when Steam starts /bin/bash (a protected binary), so Steam also passes its overlay
# as STEAM_DYLD_INSERT_LIBRARIES; Valve's hl2.sh does the same.
if [ -n "$STEAM_DYLD_INSERT_LIBRARIES" ] && [ -z "$DYLD_INSERT_LIBRARIES" ]; then
	export DYLD_INSERT_LIBRARIES="$STEAM_DYLD_INSERT_LIBRARIES"
fi
export DYLD_LIBRARY_PATH="$GAMEROOT/bin${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
export FONTCONFIG_FILE="${FONTCONFIG_FILE:-$GAMEROOT/fonts.conf}"
export SSL_CERT_FILE="${SSL_CERT_FILE:-/etc/ssl/cert.pem}"
# Steam sets the app ID when it launches the game; started by hand, the game still runs as Black Mesa.
export SteamAppId="${SteamAppId:-362890}"
ulimit -n 2048

# Steam can supply a default -game before the player's launch options.
# Pass exactly one selection to Source, preserving quoted paths across restarts.
game=bms
args=()
while [ "$#" -gt 0 ]; do
    case "$1" in
        -game)
            if [ -z "${2-}" ] || [[ "$2" == -* ]]; then
                echo "Expected a game folder after -game." >&2
                exit 2
            fi
            game=$2
            shift 2 ;;
        *) args+=("$1"); shift ;;
    esac
done

# A Workshop subscription installs Blue Shift in the game's Steam library.
# Prefer a manually installed copy if the player already has one there.
if [ "$game" = bshift ] && [ ! -f bshift/gameinfo.txt ]; then
    workshop="$GAMEROOT/../../workshop/content/362890/2424633574/bshift"
    if [ ! -f "$workshop/gameinfo.txt" ]; then
        echo "Blue Shift is missing. Install Workshop item 2424633574 or a local bshift folder." >&2
        exit 1
    fi
    game=$(cd "$workshop" && pwd -P) || exit 1
fi
set -- -game "$game" "${args[@]}"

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
