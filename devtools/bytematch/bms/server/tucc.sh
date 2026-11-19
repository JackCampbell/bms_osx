#!/bin/bash
# Compile one server TU from this checkout with its full-build command plus extra flags, e.g. GCC dumps.
# usage: tucc.sh <variant> <tu.cpp> [extra g++ flags...]
#   Object: game/server/obj_<variant>/<tu>.o; dumps (if any are requested) go to obj_logs/dump/<variant>/.
# Env: CMDLOG (default obj_logs/server_cmds.log), CPUS (docker --cpus, default 2), IMAGE.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
VAR=$1; tu=$(basename "$2"); shift 2
LOG=${CMDLOG:-$SRC/obj_logs/server_cmds.log}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
mkdir -p "$SRC/game/server/obj_$VAR" "$SRC/obj_logs/dump/$VAR"
line=$(grep -E "^echo \"---- $tu ----\"" "$LOG" | head -1 | sed -E 's/^echo "[^"]*"; //')
[ -z "$line" ] && { echo "no command for $tu" >&2; exit 1; }
line=$(echo "$line" | sed -E "s#\./obj_[A-Za-z0-9_-]+#./obj_$VAR#; s#obj_[A-Za-z0-9_-]+/#obj_$VAR/#g")
extra="$* -dumpdir /workspace/src/obj_logs/dump/$VAR/"
cmds=$(mktemp "$SRC/obj_logs/tucc.XXXXXX")
printf 'cd /workspace/src/game/server && %s %s\n' "$line" "$extra" > "$cmds"
docker run --rm --cpus "${CPUS:-2}" --name "sr2-tucc-$VAR-$$" --platform linux/amd64 -v "$SRC":/workspace/src \
  -v "$HERE/../linux/fake_cpuinfo":/proc/cpuinfo:ro "$IMAGE" bash "/workspace/src/obj_logs/${cmds##*/}" 2>&1 \
  | grep -E 'error|Error' | head -20 || true
rm -f "$cmds"
ls -l "$SRC/game/server/obj_$VAR/${tu%.*}.o"
