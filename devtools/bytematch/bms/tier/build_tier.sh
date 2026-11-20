#!/bin/bash
# Build tier0, tier1, mathlib and vstdlib with recipe r3 and match them.
# usage: build_tier.sh <variant> [proj ...]     (default: all four)
# Env: STD (C++ dialect, default gnu++11; recipe r3 used c++11), JOBS.
# tier0/assert_dialog.cpp needs SDL2 headers; the scout image only ships the amd64
# config, so a one-file shim (SDL2/_real_SDL_config.h, LP64-aware) is extracted into
# obj_logs/sdl2shim and added to the include path. Include paths do not change codegen.
# tier0.vpc compiles every TU through pch_tier0.h; the leak's own VPC generator turns that
# into `-include pch_tier0.h` on POSIX (COMPILE_FILE_WITH_PCH), the SDK vpc_linux drops it.
# Its only opt-out, PMELib.cpp, is empty on Linux, so the flag is applied project-wide.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
V=$1; shift
PROJS=${*:-tier0 tier1 mathlib vstdlib}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
SHIM=$SRC/obj_logs/sdl2shim
if [ ! -f "$SHIM/SDL2/_real_SDL_config.h" ]; then
  mkdir -p "$SHIM/SDL2"
  docker run --rm --platform linux/amd64 --cpus "${CPUS:-2}" --name "tier-sdl-$$" "$IMAGE" cat /usr/include/x86_64-linux-gnu/SDL2/_real_SDL_config.h \
    > "$SHIM/SDL2/_real_SDL_config.h"
fi
for p in $PROJS; do
  [ -f "$SRC/$p/${p}_linux32.mak" ] || cp /Volumes/Expansion/mac-ports/blackmesa-work/linux/leak/src/$p/${p}_linux32.mak "$SRC/$p/"
  # The pilot makefiles predate files this lane added to the .vpc (tier1: exprevaluator, interfaces).
  for f in $(command grep -v -E '\[\$(WINDOWS|X360|OSX|PS3)[^]]*\]|xbox[/\\]' "$SRC/$p/$p.vpc" |
             sed -n 's/^[[:space:]]*\$File[[:space:]]*"\([^"]*\.c\(pp\)\{0,1\}\)".*/\1/p' | tr '\\' '/'); do
    command grep -q "$(basename "$f") " "$SRC/$p/${p}_linux32.mak" || echo "warning: $p: $f is in $p.vpc but not in ${p}_linux32.mak" >&2
  done
  # build_proj.sh sets GCC_ExtraCompilerFlags on the make command line, which overrides the
  # project's own value (vstdlib.vpc: -U_FORTIFY_SOURCE), so carry it over explicitly.
  own=$(sed -n 's/^GCC_ExtraCompilerFlags=//p' "$SRC/$p/${p}_linux32.mak" | head -1)
  extra="-fPIC -finline-functions -fno-tree-vectorize $own"
  [ "$p" = tier0 ] && extra="$extra -I/usr/include/SDL2 -I/workspace/src/obj_logs/sdl2shim -include /workspace/src/tier0/pch_tier0.h"
  MAKEVARS_EXTRA="BASE_CXXFLAGS=-std=${STD:-gnu++11}" EXTRA="$extra" JOBS=${JOBS:-5} \
    "$SRC/devtools/bytematch/bms/linux/build_batch.sh" "$V" "$p:${p}_linux32.mak"
done
"$SRC/devtools/bytematch/bms/linux/match_all.sh" "$V" 2>&1 | grep -E "result|tier|mathlib|vstdlib"
