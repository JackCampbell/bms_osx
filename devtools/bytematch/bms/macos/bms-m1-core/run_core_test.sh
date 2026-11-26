#!/bin/bash
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../../../.." && pwd)
BUILD_ROOT=/Volumes/Expansion/mac-ports/blackmesa-work
OUT="$BUILD_ROOT/bms-m1-core"
INT12="$BUILD_ROOT/int12"
RUN=${1:?usage: run_core_test.sh <Darwin compile run>}
case "$RUN" in
  *[!A-Za-z0-9_-]*) echo "Use a single compile run name." >&2; exit 1 ;;
esac
BUILD="$OUT/$RUN"
TEST="$OUT/core-tests-$RUN"
mkdir -p "$TEST"
export TMPDIR="$TEST"

sdk=$(xcrun --show-sdk-path)
clang=$(xcrun --find clang++)
includes=(-I"$ROOT/public" -I"$ROOT/public/tier0" -I"$ROOT/public/tier1" -I"$ROOT/common")
for arch in arm64 x86_64; do
  if [ "$arch" = arm64 ]; then version=11.0; else version=10.15; fi
  libs=()
  for project in vstdlib tier1 mathlib tier0 interfaces; do
    archive="$TEST/$project-$arch.a"
    find "$BUILD/$arch/$project" -type f -name '*.o' -print > "$TEST/$project-$arch.list"
    libtool -static -no_warning_for_no_symbols -o "$archive" -filelist "$TEST/$project-$arch.list"
    libs+=("$archive")
  done
  "$clang" -arch "$arch" -isysroot "$sdk" -mmacosx-version-min="$version" \
    -std=c++11 -O2 -fno-strict-aliasing -DNDEBUG -DOSX -D_OSX -DPOSIX -D_POSIX \
    -DGNUC -DNO_HOOK_MALLOC -DNO_MEMOVERRIDE_NEW_DELETE=1 -D_DLL_EXT=.dylib \
    "${includes[@]}" "$HERE/core_test.cpp" "${libs[@]}" -liconv \
    -o "$TEST/core-$arch" > "$TEST/link-$arch.log" 2>&1
  mkdir -p "$TEST/$arch/bin"
  "$clang" -arch "$arch" -isysroot "$sdk" -mmacosx-version-min="$version" \
    -std=c++11 -dynamiclib "$HERE/core_fixture.cpp" \
    -o "$TEST/$arch/bin/libcore_fixture.dylib"
  codesign --force --sign - "$TEST/$arch/bin/libcore_fixture.dylib"
  codesign --force --sign - "$TEST/core-$arch"
  (cd "$TEST/$arch" && arch "-$arch" "$TEST/core-$arch") | tee "$TEST/$arch.txt"
done

docker run --rm --cpus 2 --platform linux/amd64 --network none \
  --name "bms-m1-core-wire-$$" \
  -v "$ROOT:/workspace/src:ro" -v "$INT12:/int12:ro" -v "$TEST:/out" \
  registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0 \
  bash -euc '
    cd /workspace/src
    export TMPDIR=/out
    lib=/int12/int3-i3/lib/public/linux32
    bin=/int12/int3-i3/game/bin
    g++-4.8 -m32 -march=i686 -msse -mfpmath=sse -std=gnu++11 -O2 \
      -fno-strict-aliasing -DNDEBUG -DLINUX -D_LINUX -DPOSIX -D_POSIX -DGNUC \
      -DNO_HOOK_MALLOC -D_DLL_EXT=.so -Ipublic -Ipublic/tier0 -Ipublic/tier1 -Icommon \
      devtools/bytematch/bms/macos/bms-m1-core/core_test.cpp \
      -Wl,--start-group "$lib/tier1.a" "$lib/mathlib.a" "$lib/interfaces.a" \
      -L"$bin" -ltier0 -lvstdlib -Wl,--end-group -lpthread -ldl -Wl,-rpath,"$bin" -o /out/core-i386
    /out/core-i386
  ' | tee "$TEST/i386.txt"

diff -u "$TEST/i386.txt" "$TEST/arm64.txt"
diff -u "$TEST/i386.txt" "$TEST/x86_64.txt"
