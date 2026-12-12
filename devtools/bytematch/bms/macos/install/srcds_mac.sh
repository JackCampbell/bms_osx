#!/bin/bash
# Black Mesa Dedicated Server (Steam app 346680).
set -e
cd "$(dirname "$0")"
export DYLD_LIBRARY_PATH="$PWD/bin${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
# A headless server can start before Steam's IPC service is available.
# Let Steamworks load the installed Mac runtime and its sibling libraries.
steam_bin="$HOME/Library/Application Support/Steam/Steam.AppBundle/Steam/Contents/MacOS"
if [ -f "$steam_bin/steamclient.dylib" ]; then
    export DYLD_LIBRARY_PATH="$DYLD_LIBRARY_PATH:$steam_bin"
fi
export SteamAppId="${SteamAppId:-346680}"
export SSL_CERT_FILE="${SSL_CERT_FILE:-/etc/ssl/cert.pem}"
ulimit -n 2048

# Steam supplies -steam -game bms. Start a LAN game unless the host overrides it.
game=bms
map=dm_crossfire
lan=1
args=()
while [ "$#" -gt 0 ]; do
    case "$1" in
        -game|+map|+sv_lan)
            option=$1
            if [ -z "${2-}" ] || [[ "$2" == [-+]* ]]; then
                echo "Expected a value after $option." >&2
                exit 2
            fi
            case "$option" in
                -game) game=$2 ;;
                +map) map=$2 ;;
                +sv_lan) lan=$2 ;;
            esac
            shift 2 ;;
        *) args+=("$1"); shift ;;
    esac
done

logs="$HOME/Library/Logs/Black Mesa"
mkdir -p "$logs"
log="$logs/server-$(date +%m%d-%H%M%S)-$$.log"
echo "Black Mesa server log: $log"
exec ./srcds_osx -console -game "$game" "${args[@]}" +sv_lan "$lan" +map "$map" >>"$log" 2>&1
