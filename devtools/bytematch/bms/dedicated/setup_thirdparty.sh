#!/bin/bash
# Stage the third-party headers the leak's dedicated/launcher/appframework/tier2 makefiles
# expect (thirdparty/SDL2, thirdparty/libedit-3.1/src) from the fork checkout. Headers only;
# the staged copies are untracked and must not be committed.
# usage: setup_thirdparty.sh [tree root]   Env: FORK (default /Volumes/Storage/sco/source-engine)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${1:-$(cd "$HERE/../../../.." && pwd)}
FORK=${FORK:-/Volumes/Storage/sco/source-engine}
mkdir -p "$SRC/thirdparty/SDL2" "$SRC/thirdparty/libedit-3.1/src"
cp "$FORK"/thirdparty/SDL/*.h "$SRC/thirdparty/SDL2/"
cp "$FORK"/thirdparty/libedit-3.1/src/*.h "$SRC/thirdparty/libedit-3.1/src/"
echo "staged SDL2 $(grep -E 'define SDL_PATCHLEVEL' "$SRC/thirdparty/SDL2/SDL_version.h" | awk '{print $3}') headers and libedit headers under $SRC/thirdparty"
