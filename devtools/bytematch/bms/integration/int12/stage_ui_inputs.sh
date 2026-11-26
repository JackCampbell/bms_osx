#!/bin/bash
# Stage the inputs the UI-module build entries need under int12/inputs (mounted at /bms-ui by
# build_int12.sh). Everything is rebuilt or extracted here; only source archives are taken from
# the bms-r5-ui-modules lane's directory.
#   inputs/rcc            Qt 5.9.9 rcc, compiled from the Qt SDK sources (the lane's command)
#   inputs/resources/     BlackMesaUI.qrc and shaders, extracted from the retail BlackMesaUI.so
#   inputs/xiph/install/  static libogg 1.3.2 and libvorbis 1.3.4 (vaudio_vorbis/build_xiph.sh)
# qt/ and qt-lib/ are empty mount points for the Qt SDK and the retail Qt libraries.
set -euo pipefail
SRC=/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-12
B=/Volumes/Expansion/mac-ports/blackmesa-work
OUT=$B/int12
LANE=$B/bms-r5-ui-modules
RETAIL=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
PY=${PY:-$B/int9/venv/bin/python}
mkdir -p "$OUT/inputs/qt" "$OUT/inputs/qt-lib" "$OUT/inputs/xiph/install" "$OUT/xiph-src"

docker run --rm --cpus 2 --platform linux/amd64 --network none --name "bms-int12-rcc-$$" \
  -v "$B/ui-r2/qt-5.9.9:/q:ro" -v "$OUT/inputs:/out" "$IMAGE" bash -euxc '
  b=/q/qtbase-opensource-src-5.9.9
  g++-4.8 -std=gnu++11 -O2 -fPIC -DQT_BOOTSTRAPPED -DQT_RCC -DQT_NO_CAST_FROM_ASCII -DQT_NO_FOREACH \
    -DQT_VERSION_MAJOR=5 -DQT_VERSION_MINOR=9 -DQT_VERSION_PATCH=9 "-DQT_VERSION_STR=\"5.9.9\"" \
    -I$b/include -I$b/include/QtCore -I$b/include/QtCore/5.9.9 -I$b/include/QtCore/5.9.9/QtCore \
    -I$b/mkspecs/linux-g++-32 -I$b/src/tools/rcc $b/src/tools/rcc/rcc.cpp $b/src/tools/rcc/main.cpp \
    $b/lib/libQt5Bootstrap.a -lz -lpthread -o /out/rcc'

rm -rf "$OUT/inputs/resources"
"$PY" -I "$SRC/blackmesaui/extract_resources.py" "$RETAIL/bin/BlackMesaUI.so" "$OUT/inputs/resources"

for a in libogg-1.3.2 libvorbis-1.3.4; do
  rm -rf "$OUT/xiph-src/$a"
  tar -xf "$LANE/xiph/$a.tar.xz" -C "$OUT/xiph-src"
done
# The libraries are built at /xiph/install inside the image, as the lane built them.
docker run --rm --cpus 2 --platform linux/amd64 --network none --name "bms-int12-xiph-$$" \
  -v "$OUT/xiph-src:/xiph/src" -v "$OUT/inputs/xiph/install:/xiph/install" \
  -v "$SRC/vaudio_vorbis/build_xiph.sh:/build_xiph.sh:ro" "$IMAGE" \
  bash /build_xiph.sh /xiph/src /xiph/install > "$OUT/xiph-src/build.log" 2>&1
ls -l "$OUT/inputs/rcc" "$OUT/inputs/xiph/install/lib/libogg.a" "$OUT/inputs/xiph/install/lib/libvorbis.a"
find "$OUT/inputs/resources" -type f
