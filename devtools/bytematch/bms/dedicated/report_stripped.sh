#!/bin/bash
# Retail-side report for the stripped launcher.so / filesystem_stdio.so, named through the
# round-3 .r3c symbol maps (/Volumes/Storage/sco/bms-survey/symbols/out/26713286/<module>.lnx.map.r3c).
# usage: report_stripped.sh <launcher|filesystem_stdio> <variant> [ded_report.py args...]
# Env: SRC (tree root), RES (result dir, default $SRC/obj_logs/res), PY (venv python).
HERE=$(cd "$(dirname "$0")" && pwd)
M=$1; V=$2; shift 2
L=${SRC:-$(cd "$HERE/../../../.." && pwd)}
RES=${RES:-$L/obj_logs/res}
PY=${PY:-$HERE/../../.venv-bms/bin/python}
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/$M.so
MAP=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/$M.lnx.map.r3c
CSV=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/$M.lnx.csv
o() { local d=$1; shift; local s=; for f in "$@"; do s+="${s:+,}$d/$f.o"; done; echo "$s"; }
mkdir -p "$RES"
case $M in
  launcher)
    D=$L/launcher/obj_$V
    $PY "$HERE/../linux/fnmatch_named.py" --quiet --no-search --retail-map "$MAP" --json "$RES/${V}_${M}.json" "$R" "$D" | head -1
    set -- "$@" launcher="$(o $D launcher reslistgenerator filesystem_init)" tier0="$D/memoverride.o" \
      tier1="$L/tier1/obj_$V" appframework="$L/appframework/obj_$V" tier2="$L/tier2/obj_$V" \
      tier3="$L/tier3/obj_$V" mathlib="$L/mathlib/obj_$V" ;;
  filesystem_stdio)
    D=$L/filesystem/obj_$V
    $PY "$HERE/../linux/fnmatch_named.py" --quiet --no-search --retail-map "$MAP" --json "$RES/${V}_${M}.json" "$R" "$D" | head -1
    set -- "$@" filesystem="$(o $D basefilesystem filesystem_async filesystem_stdio filetracker linux_support packfile QueuedLoader zip_utils kevvaluescompiler)" \
      valve_crypto="$D/crypto.o" tier0="$D/memoverride.o" tier1="$L/tier1/obj_$V" vpklib="$L/vpklib/obj_$V" \
      tier2="$L/tier2/obj_$V" mathlib="$L/mathlib/obj_$V" ;;
esac
$PY "$HERE/ded_report.py" --csv "$CSV" --map "$MAP" --bytes --json "$RES/${V}_${M}_report.json" "$R" "$@"
