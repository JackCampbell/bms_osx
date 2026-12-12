#!/bin/bash
# Rebuild the client engine's historical static dependencies for offline comparison.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
D=${STANDINS:?set STANDINS to the output tree}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
TOOLCHAINS=${TOOLCHAINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/toolchains}
[ -f "$TOOLCHAINS/gcc-4.6.3-precise/mounts.sh" ] || "$HERE/toolchains.sh" "$TOOLCHAINS"
. "$TOOLCHAINS/gcc-4.6.3-precise/mounts.sh"
mkdir -p "$D/src" "$D/build" "$D/lib/common/linux32/http"
curl_tar=curl-7.39.0.tar.gz
[ -f "$D/src/$curl_tar" ] || curl -fsSL "https://curl.se/download/$curl_tar" -o "$D/src/$curl_tar"
echo "a3a7c2b9e7416c728469eb4cb5b61e9161335df4278329e1d9cc3c194e25d795  $D/src/$curl_tar" | shasum -a 256 -c -
ssl=openssl-1.0.1j.tar.gz
[ -f "$D/src/$ssl" ] || curl -fsSL "https://www.openssl.org/source/old/1.0.1/$ssl" -o "$D/src/$ssl"
echo "1b60ca8789ba6f03e8ef20da2293b8dc131c39d83814e775069f02d26354edf3  $D/src/$ssl" | shasum -a 256 -c -
docker run --rm --platform linux/amd64 --cpus "${CPUS:-4}" --network none "${MOUNTS_GCC463[@]}" \
  -v "$D:/standins" -e JOBS="${JOBS:-4}" "$IMAGE" bash -ec '
    export LC_ALL=C
    # The linux-generic32 configuration invokes gcc by name.
    mkdir /tmp/bin
    ln -s /usr/bin/gcc-4.6 /tmp/bin/gcc
    export PATH=/tmp/bin:$PATH
    dest=/standins/lib/common/linux32/http
    cd /tmp
    tar xzf /standins/src/openssl-1.0.1j.tar.gz
    ssl=/tmp/openssl-1.0.1j
    cd "$ssl"
    ./Configure linux-generic32
    make -j"$JOBS" build_libs
    mkdir -p lib
    cp libcrypto.a libssl.a lib/
    cd /tmp
    tar xzf /standins/src/curl-7.39.0.tar.gz
    cd curl-7.39.0
    # Static OpenSSL needs libdl for its module loader.
    LIBS=-ldl CFLAGS=-O2 ./configure --without-libidn --without-libssh2 --without-librtmp \
      --disable-ldap --disable-ldaps --with-ssl="$ssl" --with-zlib || { grep -A20 "checking for SSL_connect" config.log; exit 1; }
    grep -q "^#define USE_OPENSSL 1" lib/curl_config.h
    grep -q "^#define HAVE_LIBZ 1" lib/curl_config.h
    make -j"$JOBS" -C lib libcurl.la
    cp lib/.libs/libcurl.a "$dest/libcurlssl.a"
    cp "$ssl"/lib{crypto,ssl}.a "$dest/"
  ' > "$D/build/curlssl-make.log" 2>&1 || {
    tail -30 "$D/build/curlssl-make.log" >&2
    exit 1
  }
