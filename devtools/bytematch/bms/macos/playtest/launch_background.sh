#!/bin/bash
# Use the no-focus interposer for both native and translated game launches.
set -euo pipefail
if [[ $# -lt 3 ]]; then
    echo "usage: $0 <arm64|x86_64> <libnofocus.dylib> <private-stage> [game arguments]" >&2
    exit 2
fi

arch=$1
shim=$2
stage=$3
shift 3
case "$arch" in
    arm64|x86_64) ;;
    *) echo "unsupported architecture: $arch" >&2; exit 2 ;;
esac

# Select the shell's architecture before setting DYLD variables. SIP can
# strip them when starting Apple's arch or bash executables.
if [[ $(uname -m) != "$arch" ]]; then
    exec /usr/bin/arch "-$arch" /bin/bash "$0" "$arch" "$shim" "$stage" "$@"
fi

cd "$stage"
root=$PWD
qt=$root/bin/thirdparty/qt5
if [[ -d "$qt-$arch" ]]; then
    qt=$qt-$arch
fi
lipo "$root/bms_osx" -verify_arch "$arch"
lipo "$shim" -verify_arch "$arch"
lipo "$qt/plugins/platforms/libqcocoa.dylib" -verify_arch "$arch"

export DYLD_LIBRARY_PATH="$root/bin"
export DYLD_FRAMEWORK_PATH="$qt/lib"
export DYLD_INSERT_LIBRARIES="$shim"
export QT_QPA_PLATFORM_PLUGIN_PATH="$qt/plugins/platforms"
export QT_PLUGIN_PATH="$qt/plugins"
export QML2_IMPORT_PATH="$qt/qml"
export QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1
export SDL_MAC_BACKGROUND_APP=1
export SDL_WINDOW_ACTIVATE_WHEN_RAISED=0 SDL_WINDOW_ACTIVATE_WHEN_SHOWN=0
export SteamAppId=362890 SteamGameId=362890
export XDG_CACHE_HOME="$root/.cache-background"
ulimit -n 2048
exec "$root/bms_osx" -game "$root/bms" -windowed -w 1280 -h 720 -x 1700 -y 1050 \
    -novid -nosound -nojoy -nobreakpad -condebug "$@"
