#!/bin/bash
# Collect and build the third-party link stand-ins the VPC makefiles expect. Retail links prebuilt
# archives we don't have (curl 7.39.0, OpenSSL 1.0.1j, zlib 1.2.5 by crosstool GCC 4.5.1, libpng
# 1.5.2, Crypto++ by GCC 4.8.1, a 2012-2015 libedit). Their code is excluded from the match metric;
# these stand-ins only make every module link. See STANDINS.txt in the output dir for provenance.
#
# usage: standins.sh            (idempotent; rebuilds only what is missing)
# Env:   STANDINS (output dir, default /Volumes/Expansion/mac-ports/blackmesa-work/build/standins),
#        SRC (tree root, for external/crypto++-5.6.3), IMAGE, JOBS (default 4).
#
# Layout (build_tree.sh copies lib/ into each variant's lib dir and mounts the rest):
#   lib/public/linux32/   libz.a libprotobuf.a (SDK 2013 MP 0d8dceea), libpng.a (built: upstream
#                         libpng 1.5.2, retail's version, matching the tree's public/libpng headers),
#                         libsteam_api.so libSDL2.so libopenvr_api.so (retail depot, user-provided)
#   lib/common/{linux32,ubuntu12_32}/  libcrypto.a libssl.a (SDK OpenSSL 1.0.1a), libcurl.a
#                         libcurlssl.a (SDK curl 7.21.2), libcryptopp.a (built: tree's Crypto++
#                         5.6.3 with Valve's GNUmakefile, scout g++-4.8)
#   thirdparty/libedit-3.1/src/{histedit.h,.libs/libedit.a}   upstream libedit-20150325-3.1 (+ scout
#                         libtinfo.a members: retail resolves termcap through a dlopen shim instead)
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
SDK=/Volumes/Storage/sco/source-sdk-2013
SDKREV=0d8dceea
RETAIL=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
LIBEDIT=libedit-20150325-3.1
LIBPNG=libpng-1.5.2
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
  cp "$D"/build/sdk/mp/src/lib/common/linux32/{libcurl.a,libcurlssl.a} "$D/lib/common/linux32/"
fi
cp "$RETAIL/libsteam_api.so" "$RETAIL/libopenvr_api.so" "$D/lib/public/linux32/"
cp "$RETAIL/libSDL2-2.0.so.0" "$D/lib/public/linux32/libSDL2.so"
cp "$RETAIL/libtcmalloc_minimal.so.4" "$D/syslib/libtcmalloc_minimal.so"
mkdir -p "$D/thirdparty/gperftools-2.0/.libs"
cp "$RETAIL/libtcmalloc_minimal.so.4" "$D/thirdparty/gperftools-2.0/.libs/libtcmalloc_minimal.so"
[ -f "$D/src/$LIBPNG.tar.gz" ] || curl -sSfL -o "$D/src/$LIBPNG.tar.gz" \
  "https://download.sourceforge.net/libpng/$LIBPNG.tar.gz"
[ -f "$D/src/$LIBEDIT.tar.gz" ] || curl -sSfL -o "$D/src/$LIBEDIT.tar.gz" \
  "https://thrysoee.dk/editline/$LIBEDIT.tar.gz"
if [ ! -f "$D/lib/common/linux32/libcryptopp.a" ]; then
  rsync -a --delete --exclude '*.o' "$SRC/external/crypto++-5.6.3/" "$D/build/cryptopp/"
fi

docker run --rm --platform linux/amd64 -v "$D":/standins -v "$HERE/standins":/in:ro "$IMAGE" bash -c "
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
  if [ ! -f thirdparty/libedit-3.1/src/.libs/libedit.a ]; then
    rm -rf build/$LIBEDIT && tar -xzf src/$LIBEDIT.tar.gz -C build && cd build/$LIBEDIT
    ./configure --build=x86_64-linux-gnu --host=i686-linux-gnu CC='gcc-4.8 -m32' CFLAGS='-O2' \
      AR=ar RANLIB=ranlib --disable-shared --enable-static > ../libedit-configure.log 2>&1
    make -j${JOBS:-4} > ../libedit-make.log 2>&1
    mkdir -p tinfo && cd tinfo && ar x /usr/lib/i386-linux-gnu/libtinfo.a && cd ..
    cp src/.libs/libedit.a /standins/thirdparty/libedit-3.1/src/.libs/libedit.a
    ar rs /standins/thirdparty/libedit-3.1/src/.libs/libedit.a tinfo/*.o
    cd /standins
  fi
  cp build/$LIBEDIT/src/histedit.h thirdparty/libedit-3.1/src/histedit.h
  if [ ! -f lib/common/linux32/libcryptopp.a ]; then
    cd build/cryptopp
    make -k -j${JOBS:-4} -f GNUmakefile libcryptopp.a > ../cryptopp-make.log 2>&1 || true
    test -f libcryptopp.a
    cp libcryptopp.a /standins/lib/common/linux32/ && cp libcryptopp.a /standins/lib/common/ubuntu12_32/
    cd /standins
  fi
"

{
  echo "# Link stand-ins (generated by devtools/bytematch/bms/linux/standins.sh $(date -u +%Y-%m-%dT%H:%MZ))"
  echo "# Not retail inputs: code from these archives is excluded from the match metric."
  ( cd "$D" && find lib thirdparty syslib \( -type f -o -type l \) | sort | while read -r f; do
      if [ -L "$f" ]; then echo "$f -> $(readlink "$f") (container path)"
      else echo "$f $(shasum "$f" | cut -c1-12) $(strings -a "$f" | grep -m1 -oE 'GCC: \([^)]*\) [0-9.]+' || true)"; fi
    done )
} > "$D/STANDINS.txt"
cat "$D/STANDINS.txt"
