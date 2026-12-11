#!/bin/bash
# Lane bms-r14-ivphang: load a save in a private stage (stage.py) and watch for the IVP edge-ring hang.
# usage: run.sh <stage> <out-dir> <seconds> <save> [game args...]
# Invisible, unfocused, -nosound, offline Steam stub (BMS_STEAMSTUB=1, app 480). A cfg heartbeat ("ih_beat" every
# 100 command-buffer runs) shows the main thread is alive; once the save is loaded ("Loading game" and then
# "LevelInitPostEntity" in console.log) and no beat has come for 40 s,
# (IH_HANG_SECS, default 40) the game counts as hung: a `sample` goes to <out>/hang.txt and the game is kept running for an lldb attach
# (pid in <out>/run.txt). Each beat also execs cfg/ihctl.cfg (ctl.sh writes one-shot commands there). Otherwise the game is killed after <seconds> of play. Writes <out>/run.txt.
stage=$1; out=$2; secs=$3; save=$4; shift 4
LAUNCH=/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh
mkdir -p "$out"
grep -q 'com.crowbarcollective.ih' "$stage/bms_osx" || { echo "not a private stage" >&2; exit 1; }
log=$stage/bms/console.log
rm -f "$log"
: > "$stage/bms/cfg/ihctl.cfg"
cat > "$stage/bms/cfg/ihrun.cfg" <<CFG
con_timestamp 1
engine_no_focus_sleep 0
alias ih_tick "echo ih_beat; exec ihctl; wait 100; ih_tick"
ih_tick
CFG
BMS_STEAMSTUB=1 "$LAUNCH" "$stage" +exec ihrun +load "$save" "$@" > /dev/null 2> "$out/stderr.log" &
pid=""
for i in $(seq 1 60); do
  sleep 1
  pid=$(pgrep -f "^$stage/bms_osx" | head -1)
  [ -n "$pid" ] && break
done
echo "pid $pid start $(date +%T)" > "$out/run.txt"
t0=""; last=0; lastt=$(date +%s)
while kill -0 "$pid" 2>/dev/null; do
  sleep 5
  n=$(grep -c ih_beat "$log" 2>/dev/null); n=${n:-0}
  now=$(date +%s)
  if [ -z "$t0" ] && grep -A100000 "Loading game" "$log" 2>/dev/null | grep -q LevelInitPostEntity; then
    t0=$now; lastt=$now; echo "save loaded $(date +%T)" >> "$out/run.txt"
  fi
  if [ "$n" != "$last" ]; then last=$n; [ -n "$t0" ] && lastt=$now; fi
  if [ -n "$t0" ] && [ $((now - lastt)) -ge ${IH_HANG_SECS:-40} ]; then
    echo "HANG: no beat for $((now - lastt)) s, $((lastt - t0)) s after the load ($(date +%T))" >> "$out/run.txt"
    sample "$pid" 2 -file "$out/hang.txt" >/dev/null 2>&1
    echo "sampled; kept alive for attach: pid $pid" >> "$out/run.txt"
    cp "$log" "$out/console.log"
    exit 0
  fi
  if [ -n "$t0" ] && [ $((now - t0)) -ge "$secs" ]; then echo "played $((now - t0)) s after the load, alive, beats $n" >> "$out/run.txt"; break; fi
done
kill -0 "$pid" 2>/dev/null || echo "game exited ($(date +%T))" >> "$out/run.txt"
kill "$pid" 2>/dev/null; sleep 3; kill -9 "$pid" 2>/dev/null
cp "$log" "$out/console.log" 2>/dev/null
echo "end $(date +%T)" >> "$out/run.txt"
