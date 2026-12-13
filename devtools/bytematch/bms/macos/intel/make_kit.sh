#!/bin/bash
# Build the Intel test kit: the x86_64 runtime of a thin stage (no game content) plus the test tools, to copy to an
# Intel Mac that has its own Black Mesa install. There: kit/run_test.sh "<Black Mesa folder>".
# usage: make_kit.sh <x86_64 stage game folder (stage.py --arch x86_64)> <new kit folder>
set -euo pipefail
src=$1 kit=$2
here="$(cd "$(dirname "$0")" && pwd)"
playtest="$here/../playtest"
[ -e "$kit" ] && { echo "$kit exists" >&2; exit 1; }
lipo "$src/bms_osx" -verify_arch x86_64
mkdir -p "$kit/game/bms" "$kit/tools/nofocus" "$kit/tools/steamstub"
# --safe-links keeps Qt's framework links and drops the stage's absolute links into game content.
rsync -a --safe-links "$src/bms_osx" "$src/srcds_osx" "$src/qt.conf" "$src/fonts.conf" "$src/bin" "$kit/game/"
rsync -a --safe-links "$src/bms/bin" "$src/bms/glbaseshaders_osx.cfg" "$kit/game/bms/"
cp "$here/make_stage.py" "$here/run_test.sh" "$kit/"
cp "$here/intel_probe.py" "$playtest/launch.sh" "$kit/tools/"
xcrun clang -arch x86_64 -mmacosx-version-min=10.15 -dynamiclib -O2 -fobjc-arc -framework Cocoa -framework Carbon \
    -install_name libnofocus.dylib -o "$kit/tools/nofocus/libnofocus.dylib" "$playtest/nofocus.m" 2>/dev/null
xcrun clang++ -arch x86_64 -mmacosx-version-min=10.15 -std=c++17 -dynamiclib -O2 \
    -install_name @rpath/libsteam_api.dylib -o "$kit/tools/steamstub/libsteam_api.dylib" "$playtest/steamstub/steamstub.cpp"
xcrun swiftc -target x86_64-apple-macos10.15 -O -o "$kit/tools/frontwatch" "$playtest/frontwatch.swift"
codesign -f -s - "$kit/tools/nofocus/libnofocus.dylib" "$kit/tools/steamstub/libsteam_api.dylib" "$kit/tools/frontwatch"
du -sh "$kit"
