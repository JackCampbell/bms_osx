#!/bin/bash
# Recompile one TU with the command logged in a build log, writing the object to <out.o>.
# usage: tu1.sh <build.log> <tu file name> <out.o> [extra flags...]
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
LOG=$1; TU=$2; OUT=$3; shift 3
line=$(grep -E "^echo \"---- $TU ----\"" "$LOG" | head -1 | sed -E 's/^echo "[^"]*"; mkdir -p [^ ]+ && //')
[ -z "$line" ] && { echo "no command for $TU in $LOG" >&2; exit 1; }
dir=$(echo "$line" | grep -oE 'PROJECTDIR=[^ ]+' | cut -d= -f2)
line=$(echo "$line" | sed -E "s# -MMD -MP -MF [^ ]+ -MT [^ ]+ -o [^ ]+ -c # -o /out/$(basename "$OUT") -c #")
mkdir -p "$(dirname "$OUT")"
docker run --rm --platform linux/amd64 -v "$SRC":/workspace/src -v "$(cd "$(dirname "$OUT")" && pwd)":/out \
  registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 bash -c "cd $dir && $line $*"
