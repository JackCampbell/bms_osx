#!/bin/bash
# Network registration data of the Mac dedicated server (compat_attach.sh without a client, so it
# needs no Steam client): clone the stage, run srcds_osx as the launcher's bms_osx through the
# no-focus launcher, stop at CServerPlugin::ServerActivate, dump with int13/compat_mac.py (module
# names switched to engine_srv / server_srv), kill it, and compare with the retail Linux dump.
#   usage: compat_ded.sh <int22-dir> <out-dir> [map]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$1" && pwd)
mkdir -p "$2"; out=$(cd "$2" && pwd)
map=${3:-bm_c1a0a}
launch=/Volumes/Expansion/mac-ports/blackmesa-work/playtest/nofocus/launch.sh
retail=/Volumes/Expansion/mac-ports/blackmesa-work/int12/compat/runtime-retail/compat.txt
stage=$root/s-ded
[ -e "$stage" ] || cp -c -R "$root/mac-game/game" "$stage"
rm -f "$stage/bms_osx"
cp "$stage/srcds_osx" "$stage/bms_osx"
codesign --force --sign - --options runtime --entitlements "$here/test-entitlements.plist" "$stage/bms_osx" 2>/dev/null
sed -e "s/'server.dylib'/'server_srv.dylib'/g" -e "s/'engine.dylib'/'engine_srv.dylib'/g" \
  "$here/../int13/compat_mac.py" > "$out/compat_mac_srv.py"
rm -f "$out/compat.txt"
export TMPDIR=$root/tmp
"$root/tools/frontpid" 600 > "$out/frontwatch.log" 2>&1 &
fw=$!
"$launch" "$stage" -console -insecure -norestart -ip 127.0.0.1 -port 28750 +clientport 0 +tv_enable 0 \
  +sv_lan 1 -maxplayers 4 +map "$map" < /dev/null > "$out/stdout.log" 2>&1 &
pid=$!
trap 'kill -9 $pid 2>/dev/null || true; kill $fw 2>/dev/null || true' EXIT
for _ in $(seq 1 200); do
  case $(ps -o comm= -p "$pid" 2>/dev/null) in *bms_osx) break ;; esac
  perl -e 'select undef,undef,undef,0.05'
done
{
  echo "settings set target.max-string-summary-length 256"
  echo "settings set target.process.stop-on-exec false"
  echo "settings set target.preload-symbols false"
  echo "process attach --pid $pid"
  echo "process handle SIGUSR1 SIGUSR2 SIGPIPE SIGXFSZ -n false -p true -s false"
  echo "breakpoint set -s engine_srv.dylib -n CServerPlugin::ServerActivate"
  echo "continue"
  echo "bt 6"
  echo "command script import $out/compat_mac_srv.py"
  echo "process kill"
  echo "quit 0"
} > "$out/lldb.cmds"
COMPAT_OUT="$out/compat.txt" perl -e 'alarm 420; exec @ARGV' lldb --no-lldbinit --batch -s "$out/lldb.cmds" > "$out/lldb.log" 2>&1 || true
echo "$(grep -c . "$out/compat.txt") lines"
grep '^COMPAT crc' "$out/compat.txt"
for k in serverclass message event stringtable; do echo "$k $(grep -c "^COMPAT $k " "$out/compat.txt")"; done
echo "suppressed dialogs: $(grep -c 'nofocus\] suppressed' "$out/stdout.log" || true)"
if diff "$retail" "$out/compat.txt" > "$out/compat.diff"; then echo "identical to retail"; else echo "DIFFERS from retail"; head -20 "$out/compat.diff"; exit 1; fi
