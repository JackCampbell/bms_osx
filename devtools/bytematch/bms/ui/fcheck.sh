#!/bin/bash
# Recompile one TU (tu.sh) and diff some of its functions against retail addresses.
# usage: fcheck.sh <proj log name> <file.cpp> <module> <symbol>=<addr>[:<size>] ...
# Prints "ok" or the differing lines per symbol (size defaults to the map's size).
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
LOG=$1; TU=$2; MOD=$3; shift 3
"$HERE/tu.sh" "$LOG" "$TU"
line=$(grep -E "^echo \"---- $TU ----\"" "$SRC/obj_logs/build_$LOG.log" | head -1)
pdir=$(echo "$line" | grep -oE 'PROJECTDIR=[^ ]+' | cut -d= -f2)
obj=$(echo "$line" | grep -oE ' -o [^ ]+' | awk '{print $2}')
O="$SRC/${pdir#/workspace/src/}/$obj"
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/$MOD.so
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/$MOD.lnx.csv
for spec in "$@"; do
  sym=${spec%%=*}; rest=${spec#*=}; addr=${rest%%:*}; size=${rest#*:}
  [ "$size" = "$rest" ] && size=$(awk -F, -v a="$(printf '0x%08x' "$addr")" '$1==a{print $2; exit}' "$M")
  d=$("$HERE/rdiff.sh" "$O" "$sym" "$R" "$addr" "$size" | grep -E '[|<>]' | grep -vE 'addl \$(ADDR|0x[0-9a-f]+), %ebx')
  if [ -z "$d" ]; then echo "ok   $sym"; else echo "DIFF $sym"; echo "$d" | head -${MAXL:-30}; fi
done
