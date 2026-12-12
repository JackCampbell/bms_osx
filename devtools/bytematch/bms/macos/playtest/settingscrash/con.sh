#!/bin/bash
# Run console commands in a stage through its r13poll.cfg (exec'd every ~30 command-buffer runs): con.sh <stage> "<cmds>"
P=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-settingscrash/stages/s-$1/bms/cfg/r13poll.cfg
tag=R13C$RANDOM
printf '%s; echo %s\n' "$2" "$tag" > $P
for i in $(seq 1 40); do grep -q "^$tag" /Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-settingscrash/stages/s-$1/stdout.log && break; sleep 0.25; done
: > $P
grep -q "^$tag" /Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-settingscrash/stages/s-$1/stdout.log && echo "ran: $2" || echo "NOT RUN: $2"
