#!/bin/bash
# Run the staged Mac game under lldb and print backtraces when it stops on a signal.
#   usage: [LLDB_BREAK="exit abort" LLDB_AFTER="<lldb commands>"] lldb_run.sh <game-dir> <log> [game arguments...]
# Steam's breakpad handler is disabled, so a crash is reported here and nothing is uploaded.
set -u
game=$(cd "$1" && pwd) log=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
shift 2
qt=$game/bin/thirdparty/qt5
cmds=$(mktemp)
{
  # Keep the launching terminal's privacy permissions (the tree is on a removable volume);
  # otherwise macOS asks the user to grant them to the game itself.
  echo "settings set target.inherit-tcc true"
  echo "settings set target.env-vars DYLD_LIBRARY_PATH=$game/bin DYLD_FRAMEWORK_PATH=$qt/lib QT_QPA_PLATFORM_PLUGIN_PATH=$qt/plugins/platforms QT_PLUGIN_PATH=$qt/plugins QML2_IMPORT_PATH=$qt/qml SteamAppId=362890 SteamGameId=362890"
  # extra NAME=value pairs for the game, e.g. DYLD_INSERT_LIBRARIES=/usr/lib/libgmalloc.dylib
  for pair in ${LLDB_ENV:-}; do echo "settings append target.env-vars $pair"; done
  echo "settings set target.process.stop-on-exec false"
  echo "settings set target.max-string-summary-length 256"
  echo "process handle SIGUSR1 SIGUSR2 SIGPIPE SIGXFSZ -n false -p true -s false"
  for symbol in ${LLDB_BREAK:-}; do echo "breakpoint set -n $symbol"; done
  # LLDB_TRACE symbols only print a short backtrace and continue.
  # A symbol may be written library.dylib!name to limit it to one image.
  for symbol in ${LLDB_TRACE:-}; do
    image=; case $symbol in *!*) image="-s ${symbol%%!*}"; symbol=${symbol#*!} ;; esac
    echo "breakpoint set $image -n $symbol --auto-continue true -C 'bt 6'"
  done
  echo "run"
  if [ -n "${LLDB_BREAK:-}" ]; then
    echo "bt 40"
    [ -n "${LLDB_AFTER:-}" ] && printf '%s\n' "$LLDB_AFTER"
    echo "quit 0"
  fi
} > "$cmds"
cd "$game" || exit 1
ulimit -n 2048
lldb --no-lldbinit --batch -s "$cmds" \
  -k "thread info" -k "bt 40" -k "register read pc lr x0 x1 x2 x8" -k "thread list" -k "quit 1" \
  -- "$game/bms_osx" -game bms -nobreakpad "$@" > "$log" 2>&1
status=$?
rm -f "$cmds"
exit $status
