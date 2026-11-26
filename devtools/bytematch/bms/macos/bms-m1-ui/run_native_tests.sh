#!/bin/bash
# Offscreen Qt/QML and SteamAPI_Init tests. No window, no input devices.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../../../../.." && pwd)
WORK=/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-ui
QT=/opt/homebrew/opt/qt@5
CLANG=$(xcrun --find clang++)
SDK=$(xcrun --sdk macosx --show-sdk-path)
OUT=$WORK/native-tests
mkdir -p "$OUT"
cd "$OUT"

COMMON=( -isysroot "$SDK" -arch arm64 -DOSX=1 -DPOSIX=1 -DPLATFORM_64BITS=1 -DGNUC=1
  -DSTEAM_API_EXPORTS
  -I"$ROOT" -I"$ROOT/public" -I"$ROOT/common" -I"$ROOT/stub_steam"
  -std=c++14 -fPIC )

echo "== steam_init =="
"$CLANG" "${COMMON[@]}" -c \
  "$ROOT/stub_steam/steam_api.cpp" -o steam_api.o
"$CLANG" -isysroot "$SDK" -arch arm64 -DOSX=1 -DPOSIX=1 -DPLATFORM_64BITS=1 -DGNUC=1 \
  -I"$ROOT" -I"$ROOT/public" -I"$ROOT/common" -std=c++14 -fPIC -c \
  "$ROOT/devtools/bytematch/bms/macos/bms-m1-ui/steam_init.cpp" -o steam_init.o
"$CLANG" -isysroot "$SDK" -arch arm64 steam_init.o steam_api.o -o steam_init
printf '362890\n' > steam_appid.txt
set +e
./steam_init | tee steam_init.log
steam_rc=${PIPESTATUS[0]}
set -e
echo "steam_init exit $steam_rc"

echo "== qml_offscreen =="
"$QT/bin/moc" -o moc_engine_stub.cpp "$ROOT/devtools/bytematch/bms/macos/bms-m1-ui/engine_stub.h"
"$CLANG" -isysroot "$SDK" -arch arm64 -std=c++14 -fPIC \
  -DQT_NO_DEBUG -DQT_CORE_LIB -DQT_GUI_LIB -DQT_QUICK_LIB -DQT_QML_LIB \
  -I"$QT/include" -I"$QT/include/QtCore" -I"$QT/include/QtGui" \
  -I"$QT/include/QtQuick" -I"$QT/include/QtQml" -I"$QT/include/QtNetwork" \
  -I"$ROOT/devtools/bytematch/bms/macos/bms-m1-ui" \
  -F"$QT/lib" \
  "$ROOT/devtools/bytematch/bms/macos/bms-m1-ui/qml_offscreen.cpp" \
  moc_engine_stub.cpp \
  -F"$QT/lib" -framework QtCore -framework QtGui -framework QtQuick \
  -framework QtQml -framework QtNetwork -framework OpenGL \
  -Wl,-rpath,"$QT/lib" \
  -o qml_offscreen
export QT_QPA_PLATFORM=offscreen
export QT_QUICK_BACKEND=software
mkdir -p "$OUT/png"
set +e
./qml_offscreen "$WORK/qml-ui/ui" "$OUT/png" | tee qml_offscreen.stdout
qml_rc=${PIPESTATUS[0]}
set -e
echo "qml_offscreen exit $qml_rc"

echo "== glsl120_check =="
xcrun clang -isysroot "$SDK" -arch arm64 -framework OpenGL \
  "$ROOT/devtools/bytematch/bms/macos/bms-m1-ui/glsl120_check.c" -o glsl120_check
./glsl120_check | tee glsl120_check.log
exit 0
