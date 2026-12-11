#!/bin/bash
# usage: ctl.sh <stage> "<console commands>"   One-shot commands for a game started by run.sh: written to
# cfg/gnctl.cfg, which the game execs on every heartbeat, and cleared after the next beat.
stage=$1; cfg=$stage/bms/cfg/gnctl.cfg; log=$stage/bms/console.log
n=$(grep -c gn_beat "$log")
printf '%s\n' "$2" > "$cfg"
for i in $(seq 1 60); do sleep 0.5; [ "$(grep -c gn_beat "$log")" -gt "$n" ] && break; done
: > "$cfg"
