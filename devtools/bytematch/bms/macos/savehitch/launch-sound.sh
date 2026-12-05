#!/bin/bash
# Lane bms-r13-savehitch (copy of bms-r13-soundhitch's launch-sound.sh): launch.sh with sound ON but never audible: BMS_AUDIO_MUTE=1 (always set here) gives the AudioQueue
# volume 0; BMS_AUDIO_CAPTURE=<wav> also writes the mix to that file. The engine prints "AudioQueue output muted" or
# "AudioQueue mix capture: ... (output muted)"; boom.py stops a run that does not show one of them.
root=$1; shift
case "$BMS_AUDIO_CAPTURE" in /Volumes/Expansion/*.wav|"") ;; *) echo "[launch-sound] BMS_AUDIO_CAPTURE must be a .wav under /Volumes/Expansion" >&2; exit 2;; esac
export BMS_AUDIO_MUTE=1
cd "$root" || exit 1
# Optional (BMS_WAIT_FOR_USER_GAME=1): while a bms_osx that isn't a test stage runs (a play folder such as
# int27/mac-game, bms-r9-fullscreen, or a Steam install), wait instead of competing with it for the GPU.
# Test stages are launched through this script, so they carry -nobreakpad; the user's game doesn't.
# Off by default: the user is fine with tests running while they play (2026-11-28).
user_game_running() { pgrep -fl bms_osx | grep -v -- '-nobreakpad' | grep -q .; }
if [ -n "$BMS_WAIT_FOR_USER_GAME" ] && user_game_running; then
  echo "[launch.sh] the user's Black Mesa is running: waiting until it quits" >&2
  while user_game_running; do sleep 20; done
  echo "[launch.sh] the user's game quit: launching" >&2
fi
qt="$root/bin/thirdparty/qt5"
export DYLD_LIBRARY_PATH="$root/bin"
# Steam client not running (or BMS_STEAMSTUB=1): use the offline libsteam_api stand-in (no IPC, no account data).
# BMS_STEAMSTUB=0 forces the real Steam API (for Steam-specific checks). BMS_STEAMSTUB_DIR picks another build of the
# stand-in; BMS_STEAMSTUB_UGC lists Workshop items it reports as installed (see steamstub/steamstub.cpp).
if [ "${BMS_STEAMSTUB:-auto}" = 1 ] || { [ "${BMS_STEAMSTUB:-auto}" = auto ] && ! pgrep -x steam_osx >/dev/null; }; then
  export DYLD_LIBRARY_PATH="${BMS_STEAMSTUB_DIR:-/Volumes/Expansion/mac-ports/blackmesa-work/playtest/steamstub}:$DYLD_LIBRARY_PATH"
  echo "[launch.sh] Steam client not running: using offline libsteam_api stub" >&2
fi
export DYLD_FRAMEWORK_PATH="$qt/lib"
export DYLD_INSERT_LIBRARIES=/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/libnofocus.dylib
export QT_QPA_PLATFORM_PLUGIN_PATH="$qt/plugins/platforms" QT_PLUGIN_PATH="$qt/plugins" QML2_IMPORT_PATH="$qt/qml"
export QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1
export SDL_MAC_BACKGROUND_APP=1 SDL_WINDOW_ACTIVATE_WHEN_RAISED=0 SDL_WINDOW_ACTIVATE_WHEN_SHOWN=0
# Test games run as Steam app 480 (Spacewar): Steam Cloud, the cloud on/off toggle and stats
# then never touch the user's Black Mesa (362890) account data. Never use cl_cloud_settings: setting it
# calls SetCloudEnabledForApp and turns the user's Black Mesa cloud off.
export SteamAppId=480 SteamGameId=480
echo 480 > "$root/steam_appid.txt"
ulimit -n 2048
# BMS_GAME runs another game folder (a mod such as a Workshop game's folder) instead of the stage's bms.
exec "$root/bms_osx" -game "${BMS_GAME:-$root/bms}" -windowed -w 1280 -h 720 -x 1700 -y 1050 -novid -nojoy -nobreakpad -condebug "$@"
