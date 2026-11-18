#!/bin/bash
# Decompile every retail function the manifest puts in a TU (skipping schedule/datamap boilerplate).
# usage: dectu.sh TU_BASENAME   -> /Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/dec/<TU>.c
HERE=$(cd "$(dirname "$0")" && pwd)
G=/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1
python3 "$HERE/../server/mf.py" tu "bms/$1.cpp" | awk 'NR>1 {print $1, $NF}' | \
  grep -vE "LoadedSchedules|GetDataDescMap|GetBaseMap|DataMapInit|InitCustomSchedules|LoadSchedules|CScheduleLoader|GetClassScheduleIdSpace|GetSchedulingErrorName|SquadSlotName|ServerClassInit|GetServerClass|YouForgot|CEntityFactory|_GLOBAL__sub_I" > "$G/dec/$1.lst"
"$HERE/ghidra/decomp.sh" "$G/dec/$1.lst" "$G/dec/$1.c"
grep -c "^// ====" "$G/dec/$1.c"
