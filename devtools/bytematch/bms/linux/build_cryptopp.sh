#!/bin/bash
# Build the Scout Crypto++ archive in a private stand-in tree.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
D=${STANDINS:?set STANDINS to the output tree}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
mkdir -p "$D/build" "$D/lib/common/linux32" "$D/lib/common/ubuntu12_32"
docker run --rm --platform linux/amd64 --cpus "${CPUS:-4}" \
  -v "$SRC/external/crypto++-5.61:/source:ro" -v "$D:/standins" \
  -e JOBS="${JOBS:-4}" "$IMAGE" bash -ec '
    export LC_ALL=C
    work=$(mktemp -d /standins/build/cryptopp.XXXXXXXX)
    trap "rm -rf \"$work\"" EXIT
    mkdir -p "$work/external/cryptopp" "$work/lib/ubuntu12_32/release"
    cd "$work/external/cryptopp"
    cp /source/*.cpp /source/*.h /source/GNUmakefile .
    # Scout make can return filesystem order for wildcard. Use the shell glob
    # in the C locale so ar sees the same member order on every host.
    make -j"$JOBS" CXX="g++-4.8 -m32" SRCS="$(echo *.cpp)" libcryptopp.a
    for dir in linux32 ubuntu12_32; do
      cp libcryptopp.a "/standins/lib/common/$dir/"
    done
  ' > "$D/build/cryptopp-make.log" 2>&1 || {
    tail -30 "$D/build/cryptopp-make.log" >&2
    exit 1
  }
touch "$D/build/cryptopp-5.61.stamp"
