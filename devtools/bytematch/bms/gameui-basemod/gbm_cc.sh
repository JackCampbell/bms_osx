#!/bin/bash
# Compile one GameUI source file (new files too) with the logged compile command of AddonDialog.cpp
# from obj_logs/build_gameui_<var>.log, into gameui/obj_<var>/<basename>.o. Container: bms-gbm-cc-*.
# usage: gbm_cc.sh <var> <file relative to gameui/, e.g. BlackMesa/Options.cpp> [extra g++ flags]
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
VAR=$1; FILE=$2; shift 2
LOG=$SRC/obj_logs/build_gameui_$VAR.log
[ -f "$LOG" ] || LOG=$SRC/obj_logs/build_gameui_${GBM_LOGVAR:-gbm1}.log
line=$(grep -E '^echo "---- AddonDialog.cpp ----"' "$LOG" | head -1 | sed -E 's/^echo "[^"]*"; mkdir -p [^ ]+ && //')
[ -n "$line" ] || { echo "no AddonDialog.cpp compile command in $LOG" >&2; exit 1; }
base=$(basename "$FILE" .cpp)
line=${line//obj_gbm1/obj_$VAR}
line=${line//AddonDialog.P/$base.P}
line=${line//AddonDialog.o/$base.o}
line=${line//\/workspace\/src\/gameui\/AddonDialog.cpp/\/workspace\/src\/gameui\/$FILE}
line="$line $*"
mkdir -p "$SRC/gameui/obj_$VAR"
docker run --rm --name "bms-gbm-cc-$$-$RANDOM" --platform linux/amd64 -v "$SRC":/workspace/src \
  -v "$SRC/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro \
  "$IMAGE" bash -c "cd /workspace/src/gameui && $line" 2>&1 | grep -E 'error|Error' -A3 | head -40 || true
ls -la "$SRC/gameui/obj_$VAR/$base.o" | awk '{print $5, $6, $7, $8, $9}'
