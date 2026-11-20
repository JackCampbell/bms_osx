#!/bin/bash
# Compile blackmesaui/ (Crowbar's BlackMesaUI.so) the way qmake's linux-g++-32 release profile does,
# with the scout g++-4.8, against Qt 5.9.9 headers (user-provided Qt: headers and moc only, from the
# official sources configured for linux-g++-32; the Qt libraries are not rebuilt).
# usage: bmui_build.sh <variant>          objects in blackmesaui/obj_<variant>/, moc output next to them
# Env: QT (prepared Qt tree, see the lane report), IMAGE, FILES (only these .cpp files, no moc).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
V=$1
QT=${QT:-/Volumes/Expansion/mac-ports/blackmesa-work/ui-r2/qt-5.9.9}
FASTAS=${FASTAS:-1}
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  AS_ARGS=(-v "$I386AS":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
  AS_ARGS=()
fi
B=/q/qtbase-opensource-src-5.9.9; Dq=/q/qtdeclarative-opensource-src-5.9.9; Sq=/q/qtsvg-opensource-src-5.9.9
INC="-I. -I/q/ui-r2-include -I$B/mkspecs/linux-g++-32 -I$B/include -I$B/include/QtCore -I$B/include/QtGui -I$B/include/QtNetwork \
 -I$Dq/include -I$Dq/include/QtQml -I$Dq/include/QtQuick -I$Sq/include -I$Sq/include/QtSvg"
DEFS="-D_REENTRANT -DQT_NO_DEBUG -DQT_QUICK_LIB -DQT_SVG_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_GUI_LIB -DQT_CORE_LIB"
FLAGS="-c -m32 -pipe -O2 -std=gnu++11 -Wall -W -fPIC"
cd "$SRC/blackmesaui"
CPP=${FILES:-$(ls *.cpp 2>/dev/null | tr '\n' ' ')}
MOCH=$(grep -l 'Q_OBJECT' *.h | tr '\n' ' ')
if [ -n "$FILES" ]; then MOCH=; fi
mkdir -p "obj_$V"
docker run --rm --cpus 2 --name ui-r2-bmui-$V-$$ --platform linux/amd64 -v "$SRC/blackmesaui":/s -v "$QT":/q "${AS_ARGS[@]}" -w /s "$IMAGE" bash -c "
  set -e
  for h in $MOCH; do $B/bin/moc $DEFS $INC \$h -o obj_$V/moc_\${h%.h}.cpp; done
  for f in $CPP; do echo \"---- \$f ----\"; g++-4.8 $FLAGS $DEFS $INC \$f -o obj_$V/\${f%.cpp}.o || true; done
  [ -n \"$MOCH\" ] || exit 0
  cd obj_$V; for f in moc_*.cpp; do echo \"---- \$f ----\"; g++-4.8 $FLAGS $DEFS -I/s ${INC//-I./-I/s} \$f -o \${f%.cpp}.o || true; done
" 2>&1 | tee "$SRC/obj_logs/build_blackmesaui_$V.log" | grep -E '^----|error' | head -60
ls "obj_$V"/*.o | wc -l
