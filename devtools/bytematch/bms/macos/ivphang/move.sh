#!/bin/bash
# usage: move.sh <stage> <seconds> [seed]   Random walk for a game started by run.sh (ctl.sh commands, no cheats):
# turn, run forward, jump and long-jump (+duck then +jump while running) into the walls, like a player.
stage=$1; secs=$2; RANDOM=${3:-1}
ctl=$(dirname "$0")/ctl.sh
end=$(( $(date +%s) + secs ))
"$ctl" "$stage" "cl_yawspeed 90; +speed; -speed"
while [ "$(date +%s)" -lt "$end" ]; do
  pgrep -f "^$stage/bms_osx" >/dev/null || exit 0
  turn=$(( RANDOM % 3 )); t=$(( RANDOM % 25 + 5 ))
  case $turn in 0) dir=+left; undir=-left;; 1) dir=+right; undir=-right;; *) dir=""; undir="";; esac
  case $(( RANDOM % 4 )) in
    0) act="+jump; wait 10; -jump";;
    1|2) act="+duck; wait 4; +jump; wait 10; -jump; -duck";;
    *) act="";;
  esac
  cmd="${dir:+$dir; wait $t; $undir;} +forward; wait $(( RANDOM % 40 + 10 )); $act; wait $(( RANDOM % 60 + 20 )); -forward"
  [ $(( RANDOM % 5 )) = 0 ] && cmd="$cmd; +back; wait 30; -back"
  [ $(( RANDOM % 4 )) = 0 ] && cmd="$cmd; +attack; wait 20; -attack"
  "$ctl" "$stage" "$cmd"
  sleep $(( RANDOM % 3 + 1 ))
done
