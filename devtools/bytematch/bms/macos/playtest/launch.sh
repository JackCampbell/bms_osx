#!/bin/bash
# Background launch for tests: never activates, no sound. usage: launch.sh <stage> <args...>
root=$1; shift
# BMS_ARCH=x86_64 runs a universal stage's Intel slice (Rosetta on Apple silicon). exec starts the slice that matches
# this shell, so restart the shell as that architecture first: /usr/bin/arch strips DYLD_*, which are set below.
if [ -n "$BMS_ARCH" ] && [ "$(uname -m)" != "$BMS_ARCH" ]; then
  exec /usr/bin/arch "-$BMS_ARCH" /bin/bash "$0" "$root" "$@"
fi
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
  stub="${BMS_STEAMSTUB_DIR:-/Volumes/Expansion/mac-ports/blackmesa-work/playtest/steamstub}"
  lipo "$stub/libsteam_api.dylib" -verify_arch "$(uname -m)" || { echo "[launch.sh] $stub/libsteam_api.dylib has no $(uname -m) slice" >&2; exit 1; }
  export DYLD_LIBRARY_PATH="$stub:$DYLD_LIBRARY_PATH"
  echo "[launch.sh] Steam client not running: using offline libsteam_api stub" >&2
fi
export DYLD_FRAMEWORK_PATH="$qt/lib"
# BMS_EXTRA_INSERT_LIBRARIES adds test-only libraries after libnofocus (e.g. clipboard/libprivpb.dylib, which sends the
# game's clipboard to a private pasteboard).
# BMS_NOFOCUS picks another build of the shim (one with the slice BMS_ARCH runs). Without a matching slice dyld would
# skip the shim and the game could take focus, so refuse to launch.
shim="${BMS_NOFOCUS:-/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/libnofocus.dylib}"
lipo "$shim" -verify_arch "$(uname -m)" || { echo "[launch.sh] $shim has no $(uname -m) slice" >&2; exit 1; }
export DYLD_INSERT_LIBRARIES=$shim${BMS_EXTRA_INSERT_LIBRARIES:+:$BMS_EXTRA_INSERT_LIBRARIES}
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
exec "$root/bms_osx" -game "${BMS_GAME:-$root/bms}" -windowed -w 1280 -h 720 -x 1700 -y 1050 -novid -nosound -nojoy -nobreakpad -condebug "$@"
