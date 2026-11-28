#!/bin/bash
# Black Mesa: Blue Shift, launched the way Black Mesa is:
#   FONTCONFIG_FILE="$PWD/fonts.conf" SSL_CERT_FILE=/etc/ssl/cert.pem ./bms.sh -game bms -windowed -condebug
# but with the bshift folder next to this script. Extra arguments go to the game.
# Saves, settings and console.log go into bshift.
cd "$(dirname "$0")" || exit 1
if [ ! -f bshift/gameinfo.txt ]; then
	echo "play_blueshift.sh: no bshift/gameinfo.txt in $PWD" >&2
	exit 1
fi
export FONTCONFIG_FILE="$PWD/fonts.conf" SSL_CERT_FILE=/etc/ssl/cert.pem
# "$BASH" rather than the script's #! line: a test running both scripts under another bash keeps its DYLD_ variables.
exec "$BASH" ./bms.sh -game bshift -windowed -condebug "$@"
