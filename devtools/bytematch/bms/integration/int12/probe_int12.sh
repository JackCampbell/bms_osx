#!/bin/bash
# Live compatibility probe (datatables/runtime_probe.sh) on a headless dedicated server: SendTable
# CRC, class IDs, game events, network string tables and user messages as the running modules hold
# them. Writes <int12>/compat/runtime-<tag>/{logs,plugin,compat.txt}.
#   usage: probe_int12.sh retail    retail binaries
#          probe_int12.sh int12     smoke_int12.sh's override set (13 _srv libraries + srcds_linux)
set -euo pipefail
tag=${1:?usage: probe_int12.sh retail|int12}
SRC=$(cd "$(dirname "$0")/../../../../.." && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
RET=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
CONTENT=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362891/26713286
SDK=/Volumes/Storage/sco/bms-survey/smoke-scratch/build/sdk
IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
D=$B/int12/compat/runtime-$tag
G=$B/int12/int3-i3/game
rm -rf "$D"
mkdir -p "$D/logs" "$D/plugin" "$D/override"
extra=()
case $tag in
  retail) debug=$RET; suffix= ;;
  int12)
    debug=$G; suffix=.dbg
    for f in datacache dedicated engine libtier0 libvstdlib materialsystem replay scenefilecache shaderapiempty \
             soundemittersystem studiorender vphysics; do
      cp -p "$G/bin/${f}_srv.so" "$D/override/"
    done
    cp -p "$G/bms/bin/server_srv.so" "$G/srcds_linux" "$D/override/"
    extra=(-v "$D/override:/override:ro") ;;
  *) echo "unknown tag $tag" >&2; exit 1 ;;
esac
log=$D/logs/probe.log
fifo=$D/console.fifo
mkfifo "$fifo"
docker run -i --rm --cpus 2 --platform linux/amd64 --network none --name "bms-int12-probe-$tag-$$" \
  -v "$RET:/retail:ro" -v "$CONTENT:/content:ro" -v "$SRC/devtools/bytematch/bms/smoke:/harness:ro" \
  -v "$SRC:/src:ro" -v "$SDK:/sdk:ro" -v "$D/plugin:/plugin" -v "$D/logs:/out" -v "$debug:/debug:ro" \
  ${extra[@]+"${extra[@]}"} -e DEBUG_SUFFIX="$suffix" "$IMAGE" \
  bash /src/devtools/bytematch/bms/datatables/runtime_probe.sh credits < "$fifo" > "$log" 2>&1 &
pid=$!
exec 3> "$fifo"
# Quit the server once the probe has printed everything and the server has settled.
for _ in $(seq 1 600); do
  kill -0 "$pid" 2>/dev/null || break
  if grep -q 'COMPAT complete' "$log" && grep -q 'Server is hibernating' "$log"; then
    echo quit >&3
    break
  fi
  sleep 2
done
for _ in $(seq 1 90); do kill -0 "$pid" 2>/dev/null || break; sleep 2; done
kill -0 "$pid" 2>/dev/null && docker kill "bms-int12-probe-$tag-$$" >/dev/null
exec 3>&-
rc=0; wait "$pid" || rc=$?
rm -f "$fifo"
# Server messages without a newline can precede a probe line.
grep -ao 'COMPAT .*' "$log" | tr -d '\r' > "$D/compat.txt" || true
echo "$tag: container exit $rc, $(wc -l < "$D/compat.txt") COMPAT lines, $(grep -c 'COMPAT complete' "$D/compat.txt") complete"
grep '^COMPAT crc' "$D/compat.txt"
for k in serverclass message event stringtable; do echo "$k $(grep -c "^COMPAT $k " "$D/compat.txt")"; done
