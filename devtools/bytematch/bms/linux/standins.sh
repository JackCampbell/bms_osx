#!/bin/bash
# Stage the third-party inputs for offline comparisons. Rebuild Crypto++, curl, OpenSSL
# and libedit with the i386 compilers named in the depot. Other archives, including libpng,
# still differ. All code from these libraries counts in the whole-file verdict.
# See STANDINS.txt in the output dir for provenance.
#
# usage: standins.sh            (idempotent; rebuilds only what is missing)
#        standins.sh --game-libs-only   (stage the four user-provided libraries without Docker)
# Env:   STANDINS (output dir, default /Volumes/Expansion/mac-ports/blackmesa-work/build/standins),
#        BMS_GAME_DIR (Linux Black Mesa folder), SDK (Source SDK 2013 checkout),
#        SRC (tree root, for external/crypto++-5.61), IMAGE, JOBS (default 4).
#
# Layout (build_tree.sh copies lib/ into each variant's lib dir and mounts the rest):
#   lib/public/linux32/   libz.a libprotobuf.a (SDK 2013 MP 0d8dceea), libpng.a (built: upstream
#                         libpng 1.5.2, retail's version, matching the tree's public/libpng headers),
#                         libsteam_api.so libSDL2.so libopenvr_api.so (retail depot, user-provided)
#   lib/common/{linux32,ubuntu12_32}/  libcrypto.a libssl.a (SDK OpenSSL 1.0.1a), libcurl.a (built:
#                         upstream curl 7.39.0 for replay, -O2 without SSL or zlib, stock
#                         Ubuntu 12.04 gcc-4.6), libcurlssl.a (SDK curl 7.21.2), libcryptopp.a
#                         (built: tree's Crypto++ 5.61 with Valve's GNUmakefile, Steam Runtime
#                         g++-4.8 4.8.1)
#   lib/common/linux32/http/  curl 7.39.0 with TLS, OpenSSL 1.0.1j (client engine only)
#   thirdparty/libedit-3.1/src/{histedit.h,.libs/libedit.a}   upstream libedit-20150325-3.1, stock
#                         Ubuntu 12.04 gcc-4.6 with its default -g -O2 (+ scout libtinfo.a members:
#                         retail resolves termcap through a dlopen shim instead)
#   thirdparty/telemetry/lib/libtelemetryx86.link.a   standins/telemetry_stub.c
#   thirdparty/gperftools-2.0/.libs/libtcmalloc_minimal.so   retail libtcmalloc_minimal.so.4
#                         (VPC $File of dedicated_main/launcher_main)
#   syslib/               -l<name> targets missing from the image (LIBRARY_PATH): libcurl-gnutls.so,
#                         libfontconfig.so, libfreetype.so (scout i386 runtimes), libtcmalloc_minimal.so
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
D=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
SDK=${SDK:-/Volumes/Storage/sco/source-sdk-2013}
SDKREV=0d8dceea
RETAIL=${BMS_GAME_DIR:-/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286}/bin
for library in libsteam_api.so libopenvr_api.so libSDL2-2.0.so.0 libtcmalloc_minimal.so.4; do
  if [ ! -f "$RETAIL/$library" ]; then
    echo "Missing $RETAIL/$library. Set BMS_GAME_DIR to the Linux Black Mesa folder." >&2
    exit 1
  fi
done
mkdir -p "$D/lib/public/linux32" "$D/syslib"
cp -f "$RETAIL/libsteam_api.so" "$RETAIL/libopenvr_api.so" "$D/lib/public/linux32/"
cp -f "$RETAIL/libSDL2-2.0.so.0" "$D/lib/public/linux32/libSDL2.so"
cp -f "$RETAIL/libtcmalloc_minimal.so.4" "$D/syslib/libtcmalloc_minimal.so"
mkdir -p "$D/thirdparty/gperftools-2.0/.libs"
cp -f "$RETAIL/libtcmalloc_minimal.so.4" "$D/thirdparty/gperftools-2.0/.libs/libtcmalloc_minimal.so"
if [ "${1:-}" = --game-libs-only ]; then
  exit 0
fi
LIBEDIT=libedit-20150325-3.1
LIBPNG=libpng-1.5.2
CURL=curl-7.39.0
TOOLCHAINS=${TOOLCHAINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/toolchains}
[ -f "$TOOLCHAINS/gcc-4.6.3-precise/mounts.sh" ] || "$HERE/toolchains.sh" "$TOOLCHAINS"
. "$TOOLCHAINS/gcc-4.6.3-precise/mounts.sh"
mkdir -p "$D"/lib/public/linux32 "$D"/lib/common/linux32 "$D"/lib/common/ubuntu12_32 \
  "$D"/thirdparty/libedit-3.1/src/.libs "$D"/thirdparty/telemetry/lib "$D"/syslib "$D"/src "$D"/build

if [ ! -f "$D/lib/public/linux32/libz.a" ]; then
  rm -rf "$D/build/sdk" && mkdir -p "$D/build/sdk"
  git -C "$SDK" archive $SDKREV mp/src/lib/common/linux32 mp/src/lib/public/linux32/libz.a \
    mp/src/lib/public/linux32/libprotobuf.a | tar -x -C "$D/build/sdk"
  cp "$D"/build/sdk/mp/src/lib/public/linux32/{libz.a,libprotobuf.a} "$D/lib/public/linux32/"
  for d in linux32 ubuntu12_32; do
    cp "$D"/build/sdk/mp/src/lib/common/linux32/{libcrypto.a,libssl.a} "$D/lib/common/$d/"
  done
  cp "$D"/build/sdk/mp/src/lib/common/linux32/libcurlssl.a "$D/lib/common/linux32/"
fi
[ -f "$D/src/$LIBPNG.tar.gz" ] || curl -sSfL -o "$D/src/$LIBPNG.tar.gz" \
  "https://download.sourceforge.net/libpng/$LIBPNG.tar.gz"
[ -f "$D/src/$LIBEDIT.tar.gz" ] || curl -sSfL -o "$D/src/$LIBEDIT.tar.gz" \
  "https://thrysoee.dk/editline/$LIBEDIT.tar.gz"
[ -f "$D/src/$CURL.tar.gz" ] || curl -sSfL -o "$D/src/$CURL.tar.gz" "https://curl.se/download/$CURL.tar.gz"
echo "c88a5e4af83c5f40dda8455886ac98923a9c33125699742603a88a0253fcc8c5  $D/src/$LIBEDIT.tar.gz" | shasum -a 256 -c -
echo "1ed281810348dbb61d02465c0dff854c17b826f5c5d76cce32bc0e6adca02156  $D/src/$LIBPNG.tar.gz" | shasum -a 256 -c -
echo "a3a7c2b9e7416c728469eb4cb5b61e9161335df4278329e1d9cc3c194e25d795  $D/src/$CURL.tar.gz" | shasum -a 256 -c -
if [ ! -f "$D/build/cryptopp-5.61-gcc481-r4.stamp" ] || [ ! -f "$D/lib/common/linux32/libcryptopp.a" ] || \
   [ ! -f "$D/lib/common/ubuntu12_32/libcryptopp.a" ]; then
  SRC="$SRC" STANDINS="$D" IMAGE="$IMAGE" TOOLCHAINS="$TOOLCHAINS" "$HERE/build_cryptopp.sh"
fi

docker run --rm --platform linux/amd64 --cpus "${CPUS:-4}" -e JOBS="${JOBS:-4}" "${MOUNTS_GCC463[@]}" -v "$D":/standins -v "$HERE/standins":/in:ro "$IMAGE" bash -c "
  set -e
  cd /standins
  ln -sf /usr/lib/i386-linux-gnu/libcurl-gnutls.so.4 syslib/libcurl-gnutls.so
  ln -sf /usr/lib/i386-linux-gnu/libfontconfig.so.1 syslib/libfontconfig.so
  ln -sf /usr/lib/i386-linux-gnu/libfreetype.so.6 syslib/libfreetype.so
  if ! grep -q 'libpng version 1.5.2' lib/public/linux32/libpng.a 2>/dev/null; then
    rm -rf build/$LIBPNG && tar -xzf src/$LIBPNG.tar.gz -C build && cd build/$LIBPNG
    make -f scripts/makefile.linux CC='gcc-4.8 -m32' CFLAGS='-I/usr/include -O2 -fPIC' \
      AR_RC='ar rc' RANLIB=ranlib libpng.a > ../libpng-make.log 2>&1
    cp libpng.a /standins/lib/public/linux32/libpng.a
    cd /standins
  fi
  if [ ! -f thirdparty/telemetry/lib/libtelemetryx86.link.a ]; then
    gcc-4.8 -m32 -O2 -fPIC -c /in/telemetry_stub.c -o build/telemetry_stub.o
    ar crs thirdparty/telemetry/lib/libtelemetryx86.link.a build/telemetry_stub.o
  fi
  if [ ! -f build/$LIBEDIT/src/histedit.h ] || ! grep -q 'Ubuntu/Linaro 4.6.3-1ubuntu5)' thirdparty/libedit-3.1/src/.libs/libedit.a 2>/dev/null; then
    rm -rf build/$LIBEDIT && tar -xzf src/$LIBEDIT.tar.gz -C build && cd build/$LIBEDIT
    ./configure CC=gcc-4.6 --disable-shared --enable-static > ../libedit-configure.log 2>&1
    make -j${JOBS:-4} > ../libedit-make.log 2>&1
    mkdir -p tinfo && cd tinfo && ar x /usr/lib/i386-linux-gnu/libtinfo.a && cd ..
    cp src/.libs/libedit.a /standins/thirdparty/libedit-3.1/src/.libs/libedit.a
    ar rs /standins/thirdparty/libedit-3.1/src/.libs/libedit.a tinfo/*.o
    cd /standins
  fi
  cp build/$LIBEDIT/src/histedit.h thirdparty/libedit-3.1/src/histedit.h
  # Configured with the shared library too: a static-only build defines CURL_STATICLIB and hides
  # the API, which retail's replay exports. libtool's static objects are the non-PIC ones.
  if ! grep -q 'Ubuntu/Linaro 4.6.3-1ubuntu5)' lib/common/linux32/libcurl.a 2>/dev/null || \
     ! cmp -s lib/common/linux32/libcurl.a lib/common/ubuntu12_32/libcurl.a || \
     [ ! -f build/$CURL/lib/.libs/libcurl.so ]; then
    rm -rf build/$CURL && tar -xzf src/$CURL.tar.gz -C build && cd build/$CURL
    CC=gcc-4.6 CFLAGS=-O2 ./configure --without-ssl --without-zlib --without-libidn \
      --without-libssh2 --without-librtmp --disable-ldap --disable-ldaps > ../curl-configure.log 2>&1
    make -j${JOBS:-4} -C lib > ../curl-make.log 2>&1
    cp lib/.libs/libcurl.a /standins/lib/common/linux32/libcurl.a
    cp lib/.libs/libcurl.a /standins/lib/common/ubuntu12_32/libcurl.a
    cd /standins
  fi
"

http="$D/lib/common/linux32/http"
if [ ! -s "$http/libcurlssl.a" ] || [ ! -s "$http/libssl.a" ] || [ ! -s "$http/libcrypto.a" ]; then
  STANDINS="$D" IMAGE="$IMAGE" TOOLCHAINS="$TOOLCHAINS" "$HERE/build_curlssl.sh"
fi

{
  echo "# Link stand-ins (generated by devtools/bytematch/bms/linux/standins.sh $(date -u +%Y-%m-%dT%H:%MZ))"
  echo "# Whole-file hashes include all code linked from these archives."
  ( cd "$D" && find lib thirdparty syslib \( -type f -o -type l \) | sort | while read -r f; do
      if [ -L "$f" ]; then echo "$f -> $(readlink "$f") (container path)"
      else echo "$f $(shasum "$f" | cut -c1-12) $(strings -a "$f" | grep -m1 -oE 'GCC: \([^)]*\) [0-9.]+' || true)"; fi
    done )
} > "$D/STANDINS.txt"
cat "$D/STANDINS.txt"
