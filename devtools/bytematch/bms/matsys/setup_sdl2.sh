#!/bin/bash
# Populate thirdparty/SDL2 (git-untracked) with the scout image's SDL2 2.24 headers and an
# i386 _real_SDL_config.h, so materialsystem TUs that include togl/SDL headers compile.
# Headers only: SDL2 is a user-provided redistributable and is never rebuilt.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
mkdir -p "$SRC/thirdparty/SDL2"
docker run --rm --platform linux/amd64 -v "$SRC/thirdparty/SDL2":/out "$IMAGE" bash -c '
  cp -a /usr/include/SDL2/. /out/
  sed -e "s/#define SIZEOF_VOIDP 8/#define SIZEOF_VOIDP 4/" \
    /usr/include/x86_64-linux-gnu/SDL2/_real_SDL_config.h > /out/_real_SDL_config.h
  # Debian SDL_config.h includes <SDL2/_real_SDL_config.h> from the multiarch dir; only amd64 exists.
  echo "#include \"_real_SDL_config.h\"" > /out/SDL_config.h
'
grep -n SIZEOF_VOIDP "$SRC/thirdparty/SDL2/_real_SDL_config.h"
