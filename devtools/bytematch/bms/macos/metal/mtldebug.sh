#!/bin/bash
# Run mtlrun.py and attach lldb (batch mode) to the background game to catch a crash with a backtrace.
#   mtldebug.sh <stage> <out-dir> [mtlrun args...]
stage=$1; out=$2; shift 2
mkdir -p "$out"
here=$(cd "$(dirname "$0")" && pwd)
python3 "$here/mtlrun.py" "$stage" "$out" "$@" > "$out/run.txt" 2>&1 &
runner=$!
pid=""
for i in $(seq 1 100); do
  pid=$(pgrep -f "^$stage/bms_osx" | head -1)
  [ -n "$pid" ] && break
  sleep 0.2
done
[ -z "$pid" ] && { echo "no game process"; wait $runner; exit 1; }
lldb -b -p "$pid" -o "process handle SIGSEGV SIGBUS SIGILL SIGABRT SIGTRAP -s true -p false" -o "process handle SIGPIPE SIGUSR1 SIGUSR2 -s false -p true" -o continue \
  -k "thread backtrace all" -k "register read" -k "process kill" > "$out/lldb.txt" 2>&1
wait $runner
cat "$out/run.txt"
