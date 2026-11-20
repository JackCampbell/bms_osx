#!/bin/bash
# Compile one GameUI source file (new files too) with a logged GameUI compile command (the first one in
# obj_logs/build_gameui_<var>.log; saved to obj_logs/gbm_ccline.txt for later runs), into
# gameui/obj_<var>/<basename>.o. Container: bms-gbm-cc-*.
# FASTAS=1 (default) compiles with amd64 gcc-4.8 (Rosetta) + i386 as 2.22 (byte-identical objects, 3-4x faster).
# usage: [FASTAS=1|0] gbm_cc.sh <var> <file relative to gameui/, e.g. BlackMesa/Options.cpp> [extra g++ flags]
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
FASTAS=${FASTAS:-1}
MOUNTS=()
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  MOUNTS=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
fi
VAR=$1; FILE=$2; shift 2
LOG=$SRC/obj_logs/build_gameui_$VAR.log
[ -f "$LOG" ] || LOG=$SRC/obj_logs/build_gameui_${GBM_LOGVAR:-gbm1}.log
TPL=$SRC/obj_logs/gbm_ccline.txt
if [ ! -s "$TPL" ]; then
  grep -E '^echo "---- [A-Za-z0-9_]+\.cpp ----"; mkdir -p \./obj_[a-z0-9]+ && g\+\+' "$LOG" | head -1 | python3 -c "
import re, sys
l = sys.stdin.read().strip()
m = re.match(r'echo \"---- ([A-Za-z0-9_]+)\.cpp ----\"; mkdir -p \./obj_([a-z0-9]+) && (.*)', l)
base, var, cmd = m.groups()
cmd = cmd.replace('obj_' + var + '/', 'obj_@VAR@/').replace(base + '.P', '@BASE@.P').replace(base + '.o', '@BASE@.o')
cmd = re.sub(r' -c /workspace/src/gameui/\S+\.cpp', ' -c /workspace/src/gameui/@FILE@', cmd)
print(cmd)" > "$TPL"
fi
line=$(cat "$TPL")
[ -n "$line" ] || { echo "no compile template (from $LOG)" >&2; exit 1; }
base=$(basename "$FILE" .cpp)
line=${line//@VAR@/$VAR}
line=${line//@BASE@/$base}
line=${line//@FILE@/$FILE}
line="$line $*"
mkdir -p "$SRC/gameui/obj_$VAR"
CLOG=$SRC/obj_logs/gbm_cc_$base.log
docker run --rm --cpus 2 --name "bms-gbm-cc-$$-$RANDOM" --platform linux/amd64 -v "$SRC":/workspace/src \
  -v "$SRC/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro \
  "${MOUNTS[@]+"${MOUNTS[@]}"}" \
  "$IMAGE" bash -c "cd /workspace/src/gameui && $line" > "$CLOG" 2>&1
grep -E 'error|Error' -A3 "$CLOG" | head -40 || true
ls -la "$SRC/gameui/obj_$VAR/$base.o" | awk '{print $5, $6, $7, $8, $9}'
