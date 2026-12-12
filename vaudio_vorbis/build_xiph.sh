#!/bin/bash
# Build the static Linux i386 codec libraries from the unpacked Xiph releases.
# Run inside the i386 Scout SDK with writable source directories and the stock Ubuntu 12.04
# gcc-4.6 (4.6.3-1ubuntu5) in place of the Steam Runtime rebuild: retail's codec objects carry the
# stock compiler's tag. devtools/bytematch/bms/linux/toolchains.sh stages it; pass its MOUNTS_GCC463
# to docker run. Both compilers emit the same code for these sources.
set -euo pipefail
sources=$(cd "${1:?usage: build_xiph.sh XIPH_SOURCE_DIR PREFIX}" && pwd)
mkdir -p "${2:?missing installation prefix}"
prefix=$(cd "$2" && pwd)
cd "$sources/libogg-1.3.2"
CC=gcc-4.6 CFLAGS="-O2 -fno-pic" ./configure --prefix="$prefix" --disable-shared --enable-static
make -C src clean
make -j2 -C src
make -C include install
make -C src install

cd "$sources/libvorbis-1.3.4"
CC=gcc-4.6 CFLAGS="-O3 -ffast-math -mno-ieee-fp -fno-pic" \
    ./configure --prefix="$prefix" --with-ogg="$prefix" --disable-shared --enable-static
make -C lib clean
make -j2 -C lib
make -C include install
make -C lib install
