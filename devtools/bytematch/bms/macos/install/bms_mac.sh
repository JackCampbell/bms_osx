#!/bin/bash
# Black Mesa on macOS: Steam's macOS launch entry for app 362890 runs this (appinfo.py adds the entry). The depot's
# bms.sh stays untouched for Steam; this sets what it sets on Darwin, plus the Steam overlay, and keeps the console.

GAMEROOT="$(cd "${0%/*}" && pwd)"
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

LOGS=/Volumes/Expansion/mac-ports/blackmesa-work/crash-analysis
[ -d "$LOGS" ] || LOGS="$HOME/Library/Logs/Black Mesa"
mkdir -p "$LOGS"
LOG="$LOGS/play-$(date +%m%d-%H%M).log"

STATUS=42
while [ $STATUS -eq 42 ]; do
	"$GAMEROOT/bms_osx" "$@" >> "$LOG" 2>&1
	STATUS=$?
done
exit $STATUS
