#!/bin/bash
# Integration 30's Linux i386 proof: macos/metal/linux_proof.sh (integration 22's makefiles, image and flags) over
# every Linux-built file that the bms-metal-fix3 merge touches: engine/host.cpp, engine/sys_getmodes.cpp,
# shaderdevicedx8.cpp, vertexshaderdx8.cpp and iglshaderpreload.h (public/tometal and tometal/ are macOS only).
# Every int22 object whose dependency file names one of them is rebuilt (engine and engine_srv included) and
# compared with integration 22's byte for byte. Results: <int30-dir>/linux/.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
PATTERN=
for f in host.cpp sys_getmodes.cpp vertexshaderdx8.cpp shaderdevicedx8.cpp iglshaderpreload.h; do
	PATTERN+="${PATTERN:+|}[ /]${f//./\\.}|^${f//./\\.}"
done
# GCC 4.8 pages its precompiled headers in 4 KB at a time through virtiofs: keep them in the host file cache.
( shopt -s nullglob; while :; do f=("$B"/int30/linux/objs/*/*.gch); [ ${#f[@]} -gt 0 ] && cat "${f[@]}" > /dev/null 2>&1; sleep 20; done ) &
warmer=$!
trap 'kill $warmer 2>/dev/null || true' EXIT
OUT=$B/int30/linux LANE_NAME=bms-int-30 PATTERN=$PATTERN bash "$here/../../macos/metal/linux_proof.sh"
