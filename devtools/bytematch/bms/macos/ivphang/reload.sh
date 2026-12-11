#!/bin/bash
# usage: reload.sh <stage> <save> <loads> <seconds per load> [seed]   For a game started by run.sh: play each load for
# <seconds> with move.sh (after the console commands in $IH_ONLOAD, if set), then `load <save>` again, <loads> times (the user reloaded one save 18 times before the hang).
stage=$1; save=$2; loads=$3; secs=$4; seed=${5:-1}
here=$(dirname "$0"); log=$stage/bms/console.log
for i in $(seq 1 "$loads"); do
  pgrep -f "^$stage/bms_osx" >/dev/null || exit 0
  n=$(grep -c "LevelInitPostEntity" "$log")
  echo "load $i $(date +%T)"
  [ "$i" -gt 1 ] && "$here/ctl.sh" "$stage" "-forward; -duck; -jump; -left; -right; -attack; -back; load $save"
  for k in $(seq 1 120); do [ "$(grep -c LevelInitPostEntity "$log")" -gt "$n" ] && break; [ "$i" = 1 ] && break; sleep 1; done
  sleep 3
  [ -n "$IH_ONLOAD" ] && "$here/ctl.sh" "$stage" "$IH_ONLOAD"
  "$here/move.sh" "$stage" "$secs" $((seed + i))
done
echo "done $(date +%T)"
