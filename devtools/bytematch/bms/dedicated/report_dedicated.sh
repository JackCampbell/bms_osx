#!/bin/bash
# Lane metric for dedicated_srv.so: fnmatch_named.py on the lane objects (COMMON metric) plus the
# retail-side per-component report (ded_report.py).
# usage: report_dedicated.sh <variant> [ded_report.py args...]
# Env: SRC (tree root), RES (result dir, default $SRC/obj_logs/res), PY (venv python).
HERE=$(cd "$(dirname "$0")" && pwd)
V=$1; shift
L=${SRC:-$(cd "$HERE/../../../.." && pwd)}
RES=${RES:-$L/obj_logs/res}
PY=${PY:-$HERE/../../.venv-bms/bin/python}
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/dedicated_srv.so
D=$L/dedicated/obj_$V
o() { local d=$1; shift; local s=; for f in "$@"; do s+="${s:+,}$d/$f.o"; done; echo "$s"; }
DED=$(o $D sys_ded sys_common sys_linux filesystem filesystem_init netapi SteamAppStartup conproc textconsole TextConsoleUnix)
FS=$(o $D basefilesystem filesystem_async filesystem_stdio filetracker linux_support packfile QueuedLoader zip_utils)
CRYPTO=$D/crypto.o; [ -f "$CRYPTO" ] || CRYPTO=$L/vpklib/obj_$V/crypto.o   # BMS builds it in vpklib
mkdir -p "$RES"
$PY "$HERE/../linux/fnmatch_named.py" --quiet --no-search --json "$RES/${V}_dedicated.json" "$R" "$D" | head -1
$PY "$HERE/ded_report.py" --json "$RES/${V}_dedicated_report.json" "$@" "$R" \
  dedicated="$DED" filesystem="$FS" valve_crypto="$CRYPTO" tier0="$D/memoverride.o" \
  tier1="$L/tier1/obj_$V" appframework="$L/appframework/obj_$V" mathlib="$L/mathlib/obj_$V" \
  vpklib="$L/vpklib/obj_$V" tier2="$L/tier2/obj_$V" tier3="$L/tier3/obj_$V"
