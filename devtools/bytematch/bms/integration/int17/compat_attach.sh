#!/bin/bash
# Network registration data of the running Mac game: start it in the background through the no-focus
# launcher, attach lldb to that process, stop at CServerPlugin::ServerActivate (where the Linux probe
# runs), dump with int13/compat_mac.py, kill the game, and compare with the retail Linux dump.
# The stage's bms_osx must allow debugging (probe.py's make_stage signs it with get-task-allow).
#   usage: compat_attach.sh <private-stage> <out-dir> [map]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
stage=$(cd "$1" && pwd)
mkdir -p "$2"
out=$(cd "$2" && pwd)
map=${3:-bm_c1a0a}
launch=/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh
retail=/Volumes/Expansion/mac-ports/blackmesa-work/int12/compat/runtime-retail/compat.txt
rm -f "$out/compat.txt"
"$launch" "$stage" -port 28664 +clientport 28665 +engine_no_focus_sleep 0 +map "$map" > "$out/stdout.log" 2>&1 &
pid=$!
trap 'kill -9 $pid 2>/dev/null || true' EXIT
for _ in $(seq 1 200); do
  case $(ps -o comm= -p "$pid" 2>/dev/null) in *bms_osx) break ;; esac
  /bin/sleep 0.05
done
cmds=$out/lldb.cmds
{
  echo "settings set target.max-string-summary-length 256"
  echo "settings set target.process.stop-on-exec false"
  echo "settings set target.preload-symbols false"
  echo "process attach --pid $pid"
  echo "process handle SIGUSR1 SIGUSR2 SIGPIPE SIGXFSZ -n false -p true -s false"
  echo "breakpoint set -s engine.dylib -n CServerPlugin::ServerActivate"
  echo "continue"
  echo "bt 6"
  echo "command script import $here/../int13/compat_mac.py"
  echo "process kill"
  echo "quit 0"
} > "$cmds"
COMPAT_OUT="$out/compat.txt" lldb --no-lldbinit --batch -s "$cmds" > "$out/lldb.log" 2>&1 || true
wait "$pid" 2>/dev/null || true
grep -c . "$out/compat.txt"
grep '^COMPAT crc' "$out/compat.txt"
for k in serverclass message event stringtable; do echo "$k $(grep -c "^COMPAT $k " "$out/compat.txt")"; done
if diff "$retail" "$out/compat.txt" > "$out/compat.diff"; then echo "identical to retail"; else echo "DIFFERS from retail"; head -20 "$out/compat.diff"; exit 1; fi
