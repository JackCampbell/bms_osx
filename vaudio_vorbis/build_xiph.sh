#!/bin/bash
# Build the static Linux i386 codec libraries from the unpacked Xiph releases.
# Run inside the i386 Scout SDK with GCC 4.6.3 and writable source directories.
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
