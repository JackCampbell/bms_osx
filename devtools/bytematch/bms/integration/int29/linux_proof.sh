#!/bin/bash
# Integration 29's Linux i386 proof: macos/metal/linux_proof.sh (integration 22's makefiles, image and flags) over
# every Linux-built file that integration 29's merges touch (bms-metal-firstload: gl_screen.cpp,
# vertexshaderdx8.cpp, iglshaderpreload.h; bms-r12-msaa: sys_getmodes.cpp, cmaterialsystem.cpp,
# shaderdevicedx8.cpp, newpostprocess.cpp, BlackMesaUINetworkAccessManager.cpp and its moc). public/tometal is
# macOS only. Every int22 object whose dependency file names one of them is rebuilt and compared with integration
# 22's byte for byte (int28 compared the same way, so same as int22 means same as int28). Results: <int29-dir>/linux/.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
PATTERN=
for f in gl_screen.cpp vertexshaderdx8.cpp sys_getmodes.cpp cmaterialsystem.cpp shaderdevicedx8.cpp \
	newpostprocess.cpp BlackMesaUINetworkAccessManager.cpp BlackMesaUINetworkAccessManager.h iglshaderpreload.h; do
	PATTERN+="${PATTERN:+|}[ /]${f//./\\.}|^${f//./\\.}"
done
# GCC 4.8 pages its precompiled headers in 4 KB at a time through virtiofs: keep them in the host file cache.
( shopt -s nullglob; while :; do f=("$B"/int29/linux/objs/*/*.gch); [ ${#f[@]} -gt 0 ] && cat "${f[@]}" > /dev/null 2>&1; sleep 20; done ) &
warmer=$!
trap 'kill $warmer 2>/dev/null || true' EXIT
OUT=$B/int29/linux LANE_NAME=bms-int-29 PATTERN=$PATTERN bash "$here/../../macos/metal/linux_proof.sh"
