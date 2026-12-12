#!/bin/bash
# Build the Scout Crypto++ archive in a private stand-in tree.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
D=${STANDINS:?set STANDINS to the output tree}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
TOOLCHAINS=${TOOLCHAINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/toolchains}
# Retail's Crypto++ objects carry the Steam Runtime GCC 4.8.1 (steamrt2) tag.
[ -f "$TOOLCHAINS/gcc-4.8.1-steamrt2/mounts.sh" ] || "$HERE/toolchains.sh" "$TOOLCHAINS"
. "$TOOLCHAINS/gcc-4.8.1-steamrt2/mounts.sh"
mkdir -p "$D/build" "$D/lib/common/linux32" "$D/lib/common/ubuntu12_32"
docker run --rm --platform linux/amd64 --cpus "${CPUS:-4}" "${MOUNTS_GCC481[@]}" \
  -v "$SRC/external/crypto++-5.61:/source:ro" -v "$D:/standins" \
  -e JOBS="${JOBS:-4}" "$IMAGE" bash -ec '
    export LC_ALL=C
    # Docker gives each build a private filesystem. A fixed path keeps the
    # DWARF compilation directory stable across independent rebuilds.
    work=/tmp/cryptopp
    mkdir -p "$work/external/cryptopp" "$work/lib/ubuntu12_32/release"
    cd "$work/external/cryptopp"
    cp /source/*.cpp /source/*.h /source/GNUmakefile .
    # Only the private archive uses the upstream glibc byte swaps. The engine
    # headers still use the fallback to avoid a conflict with tier1/byteswap.h.
    sed -i "/^\/\/#if defined(__GNUC__) && defined(__linux__)$/,/^\/\/#endif$/s|^//||" misc.h
    grep -qx "#define CRYPTOPP_BYTESWAP_AVAILABLE" misc.h
    # Scout make can return filesystem order for wildcard. Use the shell glob
    # in the C locale so ar sees the same member order on every host.
    # -mstackrealign: the AES-NI routines realign the stack in retail, as with the
    # VALVE flag in the tree copy of the 5.6.3 GNUmakefile.
    make -j"$JOBS" CXX="g++-4.8 -m32 -mstackrealign" SRCS="$(echo *.cpp)" libcryptopp.a
    for dir in linux32 ubuntu12_32; do
      cp libcryptopp.a "/standins/lib/common/$dir/"
    done
  ' > "$D/build/cryptopp-make.log" 2>&1 || {
    tail -30 "$D/build/cryptopp-make.log" >&2
    exit 1
  }
touch "$D/build/cryptopp-5.61-gcc481-r4.stamp"
