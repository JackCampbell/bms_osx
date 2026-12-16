#!/bin/bash
# Build the third-party libraries used by the Intel Black Mesa target.
set -euo pipefail

if [[ $# -ne 3 ]]; then
    echo "usage: $0 <prefix-directory> <scratch-directory> <core|qt>" >&2
    exit 2
fi
mkdir -p "$1" "$2"
lane=$(cd "$1" && pwd)
scratch=$(cd "$2" && pwd)
prefix=$lane/deps
downloads=$lane/downloads
logs=$lane/logs
sources=$scratch/src
build=$scratch/build
jobs=${JOBS:-4}
deployment=10.15
sdk=$(xcrun --sdk macosx --show-sdk-path)
mkdir -p "$prefix" "$downloads" "$logs" "$sources" "$build"

fetch() {
    local name=$1 url=$2 checksum=$3 archive
    archive=$downloads/${url##*/}
    if [[ -f "$sources/$name/.source-sha256" ]] &&
       [[ $(cat "$sources/$name/.source-sha256") == "$checksum" ]]; then
        return
    fi
    if [[ ! -f "$archive" ]]; then
        curl -fsSL --retry 2 "$url" -o "$archive.part"
        mv "$archive.part" "$archive"
    fi
    printf '%s  %s\n' "$checksum" "$archive" | shasum -a 256 -c
    mkdir -p "$sources/$name"
    tar xf "$archive" -C "$sources/$name" --strip-components 1
    printf '%s\n' "$checksum" > "$sources/$name/.source-sha256"
}

cmake_install() {
    local name=$1
    shift
    local dir=$build/$name
    cmake -S "$sources/$name" -B "$dir" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64 \
        -DCMAKE_OSX_SYSROOT="$sdk" -DCMAKE_OSX_DEPLOYMENT_TARGET="$deployment" \
        -DCMAKE_INSTALL_PREFIX="$prefix/$name" -DCMAKE_INSTALL_NAME_DIR="$prefix/$name/lib" \
        '-DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local' \
        -DBUILD_SHARED_LIBS=ON -DBUILD_TESTING=OFF "$@"
    cmake --build "$dir" --parallel "$jobs"
    cmake --install "$dir"
}

openssl_install() (
    local name=openssl@3
    mkdir -p "$build/$name"
    cd "$build/$name"
    "$sources/$name/Configure" darwin64-x86_64-cc shared no-tests \
        "-mmacosx-version-min=$deployment" --prefix="$prefix/$name" --libdir=lib
    make -j"$jobs"
    make install_sw install_ssldirs
)

fontconfig_install() (
    local dir=$build/fontconfig-sdk conf=$build/x86_64.ini sdk_pc=$build/sdk-pkgconfig
    python3 -m venv "$scratch/tools"
    local meson=$scratch/tools/bin/meson
    if [[ ! -x "$meson" ]]; then
        "$scratch/tools/bin/python" -m pip install --disable-pip-version-check meson==1.11.0
    fi
    # FreeType's .pc file lists these SDK libraries as private requirements.
    mkdir -p "$sdk_pc"
    printf 'Name: zlib\nDescription: macOS SDK zlib\nVersion: 1.2.12\nLibs: -lz\n' > "$sdk_pc/zlib.pc"
    printf 'Name: bzip2\nDescription: macOS SDK bzip2\nVersion: 1.0.8\nLibs: -lbz2\n' > "$sdk_pc/bzip2.pc"
    cat > "$conf" <<CONFIG
[binaries]
c = 'clang'
cpp = 'clang++'
ar = 'ar'
strip = 'strip'
pkg-config = 'pkg-config'

[host_machine]
system = 'darwin'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'

[properties]
needs_exe_wrapper = false
pkg_config_libdir = ['$prefix/freetype/lib/pkgconfig', '$prefix/libpng/lib/pkgconfig', '$sdk_pc']

[built-in options]
c_args = ['-arch', 'x86_64', '-isysroot', '$sdk', '-mmacosx-version-min=$deployment']
c_link_args = c_args
cpp_args = c_args
cpp_link_args = c_args
CONFIG
    local args=(--cross-file "$conf" --prefix "$prefix/fontconfig" --libdir lib --wrap-mode=nofallback
                --buildtype release -Ddoc=disabled -Dnls=disabled -Dtests=disabled
                -Dcache-build=disabled -Dxml-backend=expat)
    if [[ -f "$dir/build.ninja" ]]; then
        args+=(--reconfigure)
    fi
    "$meson" setup "$dir" "$sources/fontconfig" "${args[@]}"
    "$meson" compile -C "$dir" -j "$jobs"
    "$meson" install -C "$dir"
)

build_core() {
    fetch libpng https://download.sourceforge.net/libpng/libpng-1.6.59.tar.xz \
        d80dd2a38a37f803cb9b6ac7b14bd6e74ddc3b654780a8380bdf93523fdb4389
    fetch freetype https://download.savannah.gnu.org/releases/freetype/freetype-2.14.3.tar.xz \
        36bc4f1cc413335368ee656c42afca65c5a3987e8768cc28cf11ba775e785a5f
    fetch fontconfig https://gitlab.freedesktop.org/fontconfig/fontconfig/-/archive/2.18.3/fontconfig-2.18.3.tar.gz \
        9ae01e1d53acdef56010c5451cd34aa41d325b2faccd8606448d8fa01b2496b3
    fetch libogg https://downloads.xiph.org/releases/ogg/libogg-1.3.6.tar.xz \
        5c8253428e181840cd20d41f3ca16557a9cc04bad4a3d04cce84808677fa1061
    fetch libvorbis https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.xz \
        b33cc4934322bcbf6efcbacf49e3ca01aadbea4114ec9589d1b1e9d20f72954b
    fetch 'openssl@3' https://github.com/openssl/openssl/releases/download/openssl-3.6.5/openssl-3.6.5.tar.gz \
        a2157c2830efdec3788939b00c9b0638306d3f0bbb76dc4832ee503bb397df98
    fetch sdl3 https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-3.4.18.tar.gz \
        9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3
    fetch sdl2 https://github.com/libsdl-org/sdl2-compat/releases/download/release-2.32.74/sdl2-compat-2.32.74.tar.gz \
        ec68abde77e2e459c8abc4f9587b8976b5d2a657b2bfda2fb3a079b0f8924588
    fetch sdl2_mixer https://github.com/libsdl-org/SDL_mixer/releases/download/release-2.8.1/SDL2_mixer-2.8.1.tar.gz \
        cb760211b056bfe44f4a1e180cc7cb201137e4d1572f2002cc1be728efd22660

    cmake_install libpng -DPNG_TESTS=OFF -DPNG_TOOLS=OFF -DPNG_FRAMEWORK=OFF -DPNG_STATIC=OFF > "$logs/libpng.log" 2>&1
    cmake_install freetype -DCMAKE_PREFIX_PATH="$prefix/libpng" -DFT_REQUIRE_PNG=ON \
        -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON > "$logs/freetype.log" 2>&1
    fontconfig_install > "$logs/fontconfig.log" 2>&1
    cmake_install libogg > "$logs/libogg.log" 2>&1
    cmake_install libvorbis -DCMAKE_PREFIX_PATH="$prefix/libogg" \
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5 > "$logs/libvorbis.log" 2>&1
    openssl_install > "$logs/openssl.log" 2>&1
    build_curl
    build_sdl
}

build_curl() {
    fetch curl https://curl.se/download/curl-8.23.0.tar.xz \
        8dadd7d2536a314f982ad05a651b713f426bf7d02cc2c76cffb9796f2218e6c5
    cmake_install curl -DOPENSSL_ROOT_DIR="$prefix/openssl@3" -DCURL_USE_OPENSSL=ON \
        -DCURL_USE_PKGCONFIG=OFF -DCURL_USE_LIBSSH2=OFF \
        -DCURL_CA_BUNDLE=/etc/ssl/cert.pem -DCURL_USE_LIBPSL=OFF -DUSE_LIBIDN2=OFF \
        -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_NGHTTP2=OFF > "$logs/curl.log" 2>&1
}

build_sdl() {
    cmake_install sdl3 -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF > "$logs/sdl3.log" 2>&1
    cmake_install sdl2 -DCMAKE_PREFIX_PATH="$prefix/sdl3" -DSDL2COMPAT_TESTS=OFF > "$logs/sdl2.log" 2>&1
    # SDL2-compat tries SDL3 beside itself before consulting dyld's search path.
    ln -sfn ../../sdl3/lib/libSDL3.dylib "$prefix/sdl2/lib/libSDL3.dylib"
    cmake_install sdl2_mixer -DCMAKE_PREFIX_PATH="$prefix/sdl2;$prefix/libvorbis;$prefix/libogg" \
        -DSDL2MIXER_VENDORED=OFF -DSDL2MIXER_SAMPLES=OFF -DSDL2MIXER_MOD=OFF \
        -DSDL2MIXER_MIDI_FLUIDSYNTH=OFF -DSDL2MIXER_OPUS=OFF -DSDL2MIXER_WAVPACK=OFF \
        -DSDL2MIXER_VORBIS=VORBISFILE -DSDL2MIXER_VORBIS_VORBISFILE_SHARED=OFF > "$logs/sdl2_mixer.log" 2>&1
}

build_qt() (
    local version=5.15.16
    local archive=https://download.qt.io/archive/qt/5.15/$version/submodules
    local install_prefix=$prefix/qt@5
    local install_root=$scratch/qt-install qt=$scratch/qt-install$prefix/qt@5
    local arch_args=(QMAKE_APPLE_DEVICE_ARCHS=x86_64 "QMAKE_MACOSX_DEPLOYMENT_TARGET=$deployment")
    local install_args=()
    local host_qmake=/opt/homebrew/opt/qt@5/bin/qmake
    if [[ -x "$host_qmake" && $("$host_qmake" -query QT_VERSION) == "$version" ]]; then
        # qinstall just copies files. A native host tool avoids starting
        # Rosetta for each installed header and resource.
        install_args+=("QINSTALL=$host_qmake -install qinstall"
                       "QINSTALL_PROGRAM=$host_qmake -install qinstall -exe")
    fi
    fetch qtbase "$archive/qtbase-everywhere-opensource-src-$version.tar.xz" \
        b04815058c18058b6ba837206756a2c87d1391f07a0dcb0dd314f970fd041592
    if [[ ! -d "$sdk/System/Library/Frameworks/AGL.framework/Headers" ]]; then
        # Qt's Cocoa backend uses OpenGL, but its build still lists AGL.
        # Xcode 26 removed AGL (QTBUG-137687).
        sed -i '' -e '/AGL\.framework\/Headers\//d' \
            -e 's|\(/OpenGL\.framework/Headers\) \\$|\1|' \
            -e 's/ -framework AGL//' "$sources/qtbase/mkspecs/common/mac.conf"
    fi
    (
        mkdir -p "$build/qtbase"
        cd "$build/qtbase"
        "$sources/qtbase/configure" -prefix "$install_prefix" -opensource -confirm-license -release \
            -nomake examples -nomake tests -no-dbus -no-openssl -securetransport \
            -system-libpng -I "$prefix/libpng/include" -L "$prefix/libpng/lib" \
            -qt-libjpeg -no-icu -recheck-all "${arch_args[@]}"
        make -j"$jobs"
        make -j"$jobs" install INSTALL_ROOT="$install_root" "${install_args[@]}"
    ) > "$logs/qtbase.log" 2>&1
    # The install root keeps qmake's per-file installation and the subsequent
    # module builds on scratch. The built frameworks use relocatable names.
    printf '[Paths]\nPrefix=..\n' > "$qt/bin/qt.conf"

    # Retail imports Controls 2, Controls 1 Styles and GraphicalEffects.
    build_qt_module qtdeclarative 4e05de0747176a8a86a8c098ad215c2cdf1825a572b62a70b2e91cd81357408d
    build_qt_module qtsvg cc4e320084bc2882dc6e55229045ce99469946deab8c075aae06413e27100bc1
    build_qt_module qtquickcontrols2 6bdc134c7f86dcf0e416d89d96d0d1d1415ea465bceb1f360fb5badf2adcaa16
    build_qt_module qtquickcontrols e69f61d77882e840c6a72b176e104468e56d434b6427b2d212f3bac2d3fac4df
    build_qt_module qtgraphicaleffects d185813737f38352d81b3a405a9243aca1af7bfebe37aba22a4099a7031f640a
    mkdir -p "$install_prefix"
    rsync -a "$qt/" "$install_prefix/" > "$logs/qt-deploy.log" 2>&1
)

build_qt_module() {
    local name=$1 checksum=$2
    fetch "$name" "$archive/$name-everywhere-opensource-src-$version.tar.xz" "$checksum"
    (
        mkdir -p "$build/$name"
        cd "$build/$name"
        "$qt/bin/qmake" "$sources/$name/$name.pro" "${arch_args[@]}"
        make -j"$jobs"
        make -j"$jobs" install "${install_args[@]}"
    ) > "$logs/$name.log" 2>&1
}

case "$3" in
    core) build_core ;;
    qt) build_qt ;;
    *) echo "choose core or qt" >&2; exit 2 ;;
esac
