#!/bin/bash
# Headless checks for the three modules the dedicated-server smoke never loads, run on int12's
# installed binaries and on retail (the bms-r5-ui-modules lane's test programs, rebuilt here):
# import resolution, GameUI2/BlackMesaUI factory results, BlackMesaUI's embedded shaders, and the
# Vorbis codec's decode trace. No windows, no network, no Qt platform plugin.
#   usage: ui_smoke_int12.sh
set -euo pipefail
SRC=$(cd "$(dirname "$0")/../../../../.." && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
LANE=$B/bms-r5-ui-modules
RET=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
O=$B/int12/ui-smoke
rm -rf "$O"
mkdir -p "$O"
cp "$LANE/vorbis-smoke.cpp" "$LANE/resource-smoke.cpp" "$LANE/ui-factory-smoke.py" "$O/"
docker run --rm --cpus 2 --platform linux/amd64 --network none --name "bms-int12-uismoke-$$" \
  -v "$B/int12/int3-i3/game:/game:ro" -v "$RET:/retail:ro" -v "$B/ui-r2/qt-5.9.9:/sdk:ro" \
  -v "$B/int12/inputs/xiph/install:/xiph:ro" -v "$SRC/public:/public:ro" -v "$O:/out" \
  registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0 bash -c '
set -u
cd /out
q=/retail/bin/thirdparty/qt-5.9.x-linux-x86-g++-32/lib
export LD_LIBRARY_PATH=/retail/bin:$q
result=0
check() { if [ "$1" = 0 ]; then echo "$2 PASS"; else echo "$2 FAIL"; result=1; fi; }
for m in GameUI2 BlackMesaUI vaudio_vorbis; do
  out=$(ldd -r /game/bin/$m.so 2>&1); ! echo "$out" | grep -qE "not found|undefined symbol"; check $? "ldd -r $m"
done
for m in GameUI2 BlackMesaUI; do
  if [ $m = GameUI2 ]; then names="GameUI011 GameConsole004 RunGameEngine005 Unsupported"; else names="ProxyExternalUI Unsupported"; fi
  python ui-factory-smoke.py /retail/bin/$m.so $names > $m-retail.factories && \
    python ui-factory-smoke.py /game/bin/$m.so $names > $m-ours.factories && diff -u $m-retail.factories $m-ours.factories
  check $? "factories $m ($(wc -l < $m-ours.factories) names)"
done
g++-4.8 -std=gnu++11 -fPIC -I/sdk/ui-r2-include -I/sdk/qtbase-opensource-src-5.9.9/include \
  -I/sdk/qtbase-opensource-src-5.9.9/include/QtCore resource-smoke.cpp -L$q -lQt5Core -ldl -o resource-smoke && \
  ./resource-smoke /retail/bin/BlackMesaUI.so > qt-retail.resources && \
  ./resource-smoke /game/bin/BlackMesaUI.so > qt-ours.resources && diff -u qt-retail.resources qt-ours.resources
check $? "embedded shaders ($(wc -l < qt-ours.resources) resources)"
g++-4.8 -std=gnu++11 -DPOSIX -DLINUX -D_LINUX -DGNUC -DCOMPILER_GCC -DNDEBUG -I/public -I/public/tier0 \
  -I/xiph/include vorbis-smoke.cpp /xiph/lib/libvorbisenc.a /xiph/lib/libvorbis.a /xiph/lib/libogg.a \
  -lm -ldl -o vorbis-smoke && \
  timeout 60 ./vorbis-smoke /retail/bin/vaudio_vorbis.so > vorbis-retail.trace && \
  timeout 60 ./vorbis-smoke /game/bin/vaudio_vorbis.so > vorbis-ours.trace && diff -u vorbis-retail.trace vorbis-ours.trace
check $? "vorbis decode trace ($(wc -l < vorbis-ours.trace) lines)"
exit $result
'
