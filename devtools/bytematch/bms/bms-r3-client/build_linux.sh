#!/bin/bash
# Reuse a private APFS clone of the int9 objects. Compile named client objects,
# or link them with the rest of the clone using the generated VPC makefile.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "$here/../../../.." && pwd)
root=/Volumes/Expansion/mac-ports/blackmesa-work
out="$root/bms-r3-client"
linux="$src/devtools/bytematch/bms/linux"
scout=registry.gitlab.steamos.cloud/steamrt/scout/sdk
image="$scout/i386:0.20221019.0"
objects=./obj_int3-i3_client_bms
makefile=client_linux32_bms.mak
action=${1:?usage: build_linux.sh generate|compile|link|measure [object ...]}
shift

[[ -d "$out/objs/game_client_obj_int3-i3_client_bms" ]]
if [[ "$action" == measure ]]; then
  map=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3g
  retail=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so
  baseline="$root/int9/int9-final-r3g-res"
  result="$out/measure"
  object_dir="$out/objs/game_client_obj_int3-i3_client_bms"
  [[ -s "$object_dir/client.so" ]]
  mkdir -p "$result"
  python="$root/int9/venv/bin/python"
  "$python" "$linux/fnmatch_named.py" --quiet --no-search --retail-map "$map" \
    --linked "$object_dir/client.so" --json "$result/client.json" "$retail" "$object_dir"
  "$python" "$linux/../integration/int9/compare_int8.py" "$baseline" "$result" client
  exit
fi

mkdir -p "$out/int3-i3/game/bms/bin" "$out/int3-i3/logs"
ln -sfn "$out/objs/game_client_obj_int3-i3_client_bms" "$src/game/client/$objects"
if [[ ! -d "$out/int3-i3/lib" ]]; then
  cp -c -R "$root/int9/int3-i3/lib" "$out/int3-i3/lib"
fi

compiler_mounts=()
if [[ "$action" == compile ]]; then
  image="$scout:0.20221019.0"
  compiler_mounts=(-v "$root/int4/i386as:/i386as:ro" -e COMPILER_PATH=/i386as)
fi

docker run --rm -i --platform linux/amd64 --cpus 2 --name "bms-r3-client-$action-$$" \
  ${compiler_mounts[@]+"${compiler_mounts[@]}"} \
  -v "$src:/workspace/src" \
  -v "$out/objs:$out/objs" \
  -v "$out/int3-i3/lib:/workspace/src/lib" \
  -v "$out/int3-i3/game:/workspace/game" \
  -v "$root/build/standins/syslib:/standins/syslib:ro" \
  -v "$root/build/vpc/vpc_linux_leak:/vpc_linux:ro" \
  -v "$linux/fake_cpuinfo:/proc/cpuinfo:ro" \
  -e "BMS_EXTRA_FLAGS=${BMS_EXTRA_FLAGS:-}" \
  "$image" bash -s -- "$action" "$objects" "$makefile" "$@" <<'INNER'
set -euo pipefail
action=$1
objects=$2
makefile=$3
shift 3
cd /workspace/src
if [[ "$action" == generate ]]; then
  exec /vpc_linux /linux32 /nop4 /bms +client
fi

source devtools/bytematch/bms/linux/image_env.sh
cd game/client
# VPC reads every dependency file even for a single object. Keep dependency
# tracking for the objects being compiled and their precompiled header.
if [[ "$action" == compile ]]; then
  dependencies=(cbase.h.P stdafx.P _other_deps.P)
  for object in "$@"; do dependencies+=("${object%.o}.P"); done
fi
active_makefile=$(mktemp)
awk -v files="${dependencies[*]:-}" '
  BEGIN { n = split(files, paths); for (i = 1; i <= n; i++) keep[paths[i]] = 1 }
  /^-?include \$\(OBJ_DIR\)\/[^ ]+\.P$/ {
    name = $2
    sub(/^.*\//, "", name)
    if (!(name in keep)) next
  }
  { print }
' "$makefile" > "$active_makefile"
args=(-f "$active_makefile" -f ../../devtools/bytematch/bms/linux/tu_flags.mk
  -j2 CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 "BMS_MAK=$makefile"
  CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr "OBJ_DIR=$objects"
  'ARCH_FLAGS=-m32 -march=i686 -msse -mfpmath=sse' BASE_CXXFLAGS=-std=gnu++11
  "GCC_ExtraCompilerFlags=-fPIC -finline-functions -fno-tree-vectorize $BMS_EXTRA_FLAGS")
case "$action" in
  compile)
    targets=()
    for object in "$@"; do
      [[ "$object" == *.o && "$object" != */* ]]
      targets+=("$objects/$object")
    done
    [[ ${#targets[@]} -gt 0 ]]
    rm -f "${targets[@]}"
    exec make "${args[@]}" "${targets[@]}"
    ;;
  link)
    # Objects are built explicitly above. Their dependency timestamps belong to
    # the original checkout, so do not use them to decide what to rebuild here.
    for object in "$objects"/*.o; do args+=(-o "$object"); done
    rm -f "$objects/client.so"
    make "${args[@]}" "$objects/client.so"
    [[ -s "$objects/client.so" ]]
    ;;
  *) exit 2 ;;
esac
INNER
