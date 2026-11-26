#!/bin/bash
# Integration 11 headless smoke test: integration 10's four suites with int11's installed binaries
# (13 _srv libraries + srcds_linux) swapped into the retail dedicated server.
#   usage: smoke_int11.sh          (container names bms-int11-smoke-*, --rm --cpus 2 --network none)
set -uo pipefail
SRC=$(cd "$(dirname "$0")/../../../../.." && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
G=$B/int11/int3-i3/game
OVR=$B/int11/smoke-override
OUT=${SMOKE_OUT:-$B/int11/smoke}
H=$SRC/devtools/bytematch/bms/smoke
mkdir -p "$OVR" "$OUT"
rm -f "$OVR"/*
for f in datacache dedicated engine libtier0 libvstdlib materialsystem replay scenefilecache shaderapiempty \
         soundemittersystem studiorender vphysics; do
  cp -p "$G/bin/${f}_srv.so" "$OVR/" || exit 1
done
cp -p "$G/bms/bin/server_srv.so" "$G/srcds_linux" "$OVR/" || exit 1
suites=(default sp_mp mp_sweep st_xen_clean)
maps=(credits bm_c1a0a dm_crossfire bm_c2a5a)
steps=("$H/steps/default.steps" "$H/steps/sp_mp.steps" "$B/smoke-int8/mp_sweep.steps" "$B/smoke-int8/st_xen_clean.steps")
result=0
for i in "${!suites[@]}"; do
  s=${suites[$i]}
  if CNAME=bms-int11-smoke "$H/smoke.sh" --override "$OVR" --out "$OUT/$s" --steps "${steps[$i]}" \
       --map "${maps[$i]}" > "$OUT/$s.log" 2>&1; then
    echo "$s PASS"
  else
    echo "$s FAIL"; tail -15 "$OUT/$s.log"; result=1
  fi
done
exit $result
