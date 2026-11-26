#!/bin/bash
# Compile named server objects, or relink from the lane's existing objects.
# Usage: server.sh (server | server_srv) (--link | object-name ...)
set -euo pipefail
src=$(cd "$(dirname "$0")/../../../.." && pwd)
work=/Volumes/Expansion/mac-ports/blackmesa-work
out=${OUT:-$work/bms-r3-military}
module=${1:?Specify server or server_srv}
shift
[ "$#" -gt 0 ] || { echo "Specify --link or one or more object names" >&2; exit 2; }
case "$module" in
  server) config=server_linux32_bms.mak; objects=obj_int3-i3_server_bms ;;
  server_srv) config=server_linux32_srv_bms.mak; objects=obj_int3-i3_srv_server_bms ;;
  *) exit 2 ;;
esac
probe_flags=
if [ "${BMS_PROBE:-0}" = 1 ]; then
  [ "$1" != --link ] || { echo "Linking requires the full object set" >&2; exit 2; }
  objects=obj_r3_military_probe_$module
  mkdir -p "$out/objs/game_server_$objects"
  probe_flags=${BMS_PROBE_FLAGS:-}
fi
clone=$out/objs/game_server_$objects
[ -d "$clone" ]
ln -sfn "$clone" "$src/game/server/$objects"
if [ "$1" = --link ]; then
  # Docker can stop the link before the in-container fallback runs.
  trap 'if [ -f "$clone/$module.previous" ]; then
    mv -f "$clone/$module.previous" "$clone/$module.so"
  fi' EXIT
fi
linux=$src/devtools/bytematch/bms/linux
STANDINS=${STANDINS:-$work/build/standins}
SRC=$src
. "$linux/standin_mounts.sh"
image=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
if [ "${1:-}" != --link ]; then
  image=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  MOUNTS+=(-v "$work/int4/i386as:/i386as:ro" -e COMPILER_PATH=/i386as)
fi
docker run --rm --cpus 2 --platform linux/amd64 --name "bms-r3-military-$module-$$" \
  -e "BMS_PROBE_FLAGS=$probe_flags" \
  -v "$src:/workspace/src" -v "$clone:$clone" \
  -v "$work/int9/int3-i3/lib:/workspace/src/lib:ro" \
  "${MOUNTS[@]}" -v "$linux/image_env.sh:/image_env.sh:ro" \
  "$image" \
  bash -ec '
    . /image_env.sh
    cd /workspace/src/game/server
    module=$1 config=$2 objects=./$3
    shift 3
    # The generated makefile skips old .P files when MAKECMDGOALS contains
    # clean. The actual targets below are either named objects or a single link.
    args=(-f "$config" MAKECMDGOALS=clean CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1
      CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr
      OBJ_DIR="$objects" "ARCH_FLAGS=-m32 -march=i686 -msse -mfpmath=sse"
      BASE_CXXFLAGS=-std=gnu++11 "GCC_ExtraCompilerFlags=-fPIC -finline-functions -fno-tree-vectorize $BMS_PROBE_FLAGS")
    if [ "${1:-}" = --link ]; then
      for object in "$objects"/*.o; do args+=(-o "$object"); done
      mv "$objects/$module.so" "$objects/$module.previous"
      if make -j2 "${args[@]}" "$objects/$module.so"; then
        rm "$objects/$module.previous"
      else
        mv "$objects/$module.previous" "$objects/$module.so"
        exit 1
      fi
    else
      for object in "$@"; do args+=("$objects/$object.o"); done
      make -j2 "${args[@]}"
    fi
  ' bash "$module" "$config" "$objects" "$@"
