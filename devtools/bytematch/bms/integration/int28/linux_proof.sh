#!/bin/bash
# Integration 28's Linux i386 proof: macos/metal/linux_proof.sh (integration 22's makefiles, image and flags) over
# every Linux-built file that differs from integration 26, which is integration 27's six files and the engine's
# staticpropmgr.cpp (the video-mode crash fix). Every int22 object whose dependency file names one of them is
# rebuilt and compared with integration 22's byte for byte. Results: <int28-dir>/linux/.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
OUT=$B/int28/linux LANE_NAME=bms-int-28 \
PATTERN='togl/rendermechanism\.h|launcher/launcher\.cpp|appframework/sdlmgr\.cpp|BlackMesaUIRenderer\.cpp|BlackMesaUIInstance\.cpp|BlackMesaUINetworkAccessManager\.cpp|engine/staticpropmgr\.cpp|^staticpropmgr\.cpp|[ /]staticpropmgr\.cpp' \
	bash "$here/../../macos/metal/linux_proof.sh"
