#!/bin/bash
# Compile an experimental copy of one TU with that TU's logged compile command, without touching the
# tree's object, and diff functions against retail addresses.
# usage: exp.sh <proj log name, e.g. gameui2_ui10> <file.cpp> <alt.cpp> <module> <symbol>=<addr>[:<size>] ...
#   alt.cpp sits in the same directory as file.cpp (so relative includes work); the object goes to
#   obj_logs/exp/<alt>.o. Prints "ok" or the differing lines per symbol (size defaults to the CSV's).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
FASTAS=${FASTAS:-1}
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  AS_ARGS=(-v "$I386AS":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
  AS_ARGS=()
fi
LOG=$SRC/obj_logs/build_$1.log; TU=$2; ALT=$3; MOD=$4; shift 4
line=$(grep -E "^echo \"---- $TU ----\"" "$LOG" | head -1 | sed -E 's/^echo "[^"]*"; mkdir -p [^ ]+ && //')
[ -n "$line" ] || { echo "no compile command for $TU in $LOG" >&2; exit 1; }
pdir=$(echo "$line" | grep -oE 'PROJECTDIR=[^ ]+' | cut -d= -f2)
mkdir -p "$SRC/obj_logs/exp"
out=/workspace/src/obj_logs/exp/${ALT%.cpp}.o
line=$(echo "$line" | sed -E "s# -MMD -MP -MF [^ ]+ -MT [^ ]+##; s# -o [^ ]+# -o $out#; s#([ /])$TU( |\$)#\1$ALT\2#")
docker run --rm --cpus 2 --name ui-r2-exp-$$ --platform linux/amd64 -v "$SRC":/workspace/src \
  -v "$HERE/../linux/fake_cpuinfo":/proc/cpuinfo:ro -v "$HERE/../linux/image_env.sh":/image_env.sh:ro "${AS_ARGS[@]}" \
  "$IMAGE" bash -c ". /image_env.sh; cd $pdir && $line" 2>&1 | grep -E 'error' | head -5 || true
O="$SRC/obj_logs/exp/${ALT%.cpp}.o"
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/$MOD.so
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/$MOD.lnx.csv
for spec in "$@"; do
  sym=${spec%%=*}; rest=${spec#*=}; addr=${rest%%:*}; size=${rest#*:}
  [ "$size" = "$rest" ] && size=$(awk -F, -v a="$(printf '0x%08x' "$addr")" '$1==a{print $2; exit}' "$M")
  d=$("$HERE/rdiff.sh" "$O" "$sym" "$R" "$addr" "$size" | grep -E '[|<>]' | grep -vE 'addl \$(ADDR|0x[0-9a-f]+), %ebx' || true)
  if [ -z "$d" ]; then echo "ok   $sym"; else echo "DIFF $sym ($(echo "$d" | wc -l) lines)"; echo "$d" | head -${MAXL:-30}; fi
done
