# Black Mesa for macOS: the whole build in one CMake file.
#
# This is the macOS build that `waf configure --build-games=bms` runs
# (devtools/bytematch/bms/macos/build: bms_darwin.py, wscript, projects.json),
# written out for CMake. Every project, its sources in link order, defines,
# include paths, libraries and frameworks are listed below.
#
#   brew install sdl2 sdl2_mixer freetype fontconfig curl openssl@3 libogg libvorbis libpng qt@5
#   cmake -S . -B build -G Ninja
#   cmake --build build
#
# Options:
#   -DBUILD_BMS=<dir>              Black Mesa folder the game binaries are built into
#                                  (default /Users/jack/Desktop/Games/bms)
#   -DBMS_ARCH=arm64|x86_64        target architecture (default: this Mac's)
#   -DBMS_DEDICATED=ON             build only the native dedicated server
#   -DBMS_BREW_OPT=<dir>           Homebrew opt directory for the target architecture
#   -DBMS_STEAM_API=<dylib>        native Steamworks dylib (default: download the Steamworks redistributable)
#   -DBMS_SANITIZE=<list>          -fsanitize= value, e.g. address
#   -DBMS_JOBS=<n>                 parallel jobs with Ninja (default 4, as the waf build)
#
# Output layout: BUILD_BMS/bms_osx, BUILD_BMS/srcds_osx, BUILD_BMS/bin/*.so,
# BUILD_BMS/bms/bin/*.so. Modules are named .so (_DLL_EXT=.so, _srv.so).
# Static libraries stay in the CMake build folder (build/lib/*.a).
cmake_minimum_required(VERSION 3.21)

if(NOT CMAKE_HOST_APPLE)
  message(FATAL_ERROR "The Black Mesa build requires macOS")
endif()

execute_process(COMMAND uname -m OUTPUT_VARIABLE BMS_HOST_ARCH OUTPUT_STRIP_TRAILING_WHITESPACE)
set(BMS_ARCH "${BMS_HOST_ARCH}" CACHE STRING "Target architecture: arm64 or x86_64")
set_property(CACHE BMS_ARCH PROPERTY STRINGS arm64 x86_64)
if(BMS_ARCH STREQUAL "arm64")
  set(BMS_MACOS_MIN 11.0)
elseif(BMS_ARCH STREQUAL "x86_64")
  set(BMS_MACOS_MIN 10.15)
else()
  message(FATAL_ERROR "Unsupported Mac architecture ${BMS_ARCH}")
endif()
set(CMAKE_OSX_ARCHITECTURES "${BMS_ARCH}" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "${BMS_MACOS_MIN}" CACHE STRING "" FORCE)

project(BlackMesa LANGUAGES C CXX OBJCXX)

option(BMS_DEDICATED "Build only the native dedicated server" OFF)
set(BMS_BREW_OPT "" CACHE PATH "Homebrew opt directory for the target architecture")
set(BMS_STEAM_API "" CACHE FILEPATH "Native Steamworks or Steam bridge dylib (default: download the redistributable)")
set(BMS_SANITIZE "" CACHE STRING "Build with -fsanitize=<value>")
set(BMS_JOBS 4 CACHE STRING "Parallel compile and link jobs (Ninja)")
set(BUILD_BMS "/Users/jack/Desktop/Games/bms" CACHE PATH "Black Mesa folder the game binaries are built into")

set_property(GLOBAL APPEND PROPERTY JOB_POOLS bms=${BMS_JOBS})
set(CMAKE_JOB_POOL_COMPILE bms)
set(CMAKE_JOB_POOL_LINK bms)
set(CMAKE_SKIP_BUILD_RPATH ON)

# ---------------------------------------------------------------------------
# Compiler flags (bms_darwin.py). Aliasing, floating-point and null-check
# behaviour as in the Linux release build. Fused multiply-add stays off
# (IVP relies on a*b - a*b being zero).
# ---------------------------------------------------------------------------
set(BMS_SANITIZE_FLAGS)
if(BMS_SANITIZE)
  list(APPEND BMS_SANITIZE_FLAGS -fsanitize=${BMS_SANITIZE} -fno-sanitize=vptr)
  string(REPLACE "," ";" _sanitizers "${BMS_SANITIZE}")
  if("address" IN_LIST _sanitizers)
    list(APPEND BMS_SANITIZE_FLAGS -fsanitize-recover=address)
  endif()
endif()

add_compile_options(
  ${BMS_SANITIZE_FLAGS}
  -O2 -fPIC -fno-omit-frame-pointer -g -fno-strict-aliasing -ffast-math -fno-finite-math-only
  -ffp-contract=off -fsigned-char -fno-delete-null-pointer-checks -Werror=return-type
  $<$<COMPILE_LANGUAGE:CXX,OBJCXX>:-std=gnu++11>)
add_link_options(${BMS_SANITIZE_FLAGS} -Wl,-headerpad_max_install_names)
if(BMS_ARCH STREQUAL "arm64")
  add_link_options(-Wl,-dead_strip,-dead_strip_dylibs)
endif()

add_compile_definitions(
  OSX=1 _OSX=1 POSIX=1 _POSIX=1 PLATFORM_POSIX=1
  PLATFORM_64BITS=1 GNUC COMPILER_GCC NO_HOOK_MALLOC
  NO_MEMOVERRIDE_NEW_DELETE OVERRIDE_V_DEFINES _DARWIN_UNLIMITED_SELECT
  FD_SETSIZE=10240 VPROF_LEVEL=1)
if(BMS_ARCH STREQUAL "arm64")
  add_compile_definitions(PLATFORM_ARM64=1)
else()
  # Clang rejects Crypto++ 5.6.1's Intel-syntax inline assembly. The define
  # changes class alignment in its headers, so every file gets it.
  add_compile_definitions(CRYPTOPP_DISABLE_ASM)
endif()

# On x86_64 the Metal renderer modules need macOS 11 (the rest runs on 10.15).
set(BMS_METAL_MIN)
if(BMS_ARCH STREQUAL "x86_64")
  set(BMS_METAL_MIN -mmacosx-version-min=11.0)
endif()

# ---------------------------------------------------------------------------
# Homebrew dependencies
# ---------------------------------------------------------------------------
set(BMS_FORMULAE sdl2 freetype fontconfig curl libogg libvorbis sdl2_mixer qt@5 openssl@3 libpng)
if(BMS_BREW_OPT)
  set(BMS_BREW "${BMS_BREW_OPT}")
else()
  # An arm64 SDK can supply the Intel compile pass. Intel linkage still
  # requires Intel slices, so prefer /usr/local/opt when they are installed.
  set(_intel_brew ON)
  foreach(_formula IN LISTS BMS_FORMULAE)
    if(NOT IS_DIRECTORY "/usr/local/opt/${_formula}")
      set(_intel_brew OFF)
    endif()
  endforeach()
  if(BMS_ARCH STREQUAL "x86_64" AND _intel_brew)
    set(BMS_BREW /usr/local/opt)
  else()
    if(BMS_ARCH STREQUAL "arm64")
      set(BMS_BREW /opt/homebrew/opt)
    else()
      set(BMS_BREW /usr/local/opt)
    endif()
    find_program(BMS_BREW_EXE brew)
    if(BMS_BREW_EXE AND BMS_HOST_ARCH STREQUAL BMS_ARCH)
      execute_process(COMMAND "${BMS_BREW_EXE}" --prefix OUTPUT_VARIABLE _prefix OUTPUT_STRIP_TRAILING_WHITESPACE)
      if(_prefix)
        set(BMS_BREW "${_prefix}/opt")
      endif()
    endif()
  endif()
endif()

if(BMS_DEDICATED)
  set(_needed sdl2 curl)
else()
  set(_needed ${BMS_FORMULAE})
endif()
set(_missing)
foreach(_formula IN LISTS _needed)
  if(NOT IS_DIRECTORY "${BMS_BREW}/${_formula}")
    list(APPEND _missing ${_formula})
  endif()
endforeach()
if(_missing)
  list(JOIN _missing " " _missing)
  message(FATAL_ERROR "Missing under ${BMS_BREW}: ${_missing}. Install them with: brew install ${_missing}")
endif()

# Packages: BMS_<NAME>_INCLUDES / _LIBDIRS / _LIBS / _CXXFLAGS / _LINKFLAGS.
macro(bms_package key formula library headers)
  set(BMS_${key}_INCLUDES "${BMS_BREW}/${formula}/include/${headers}")
  set(BMS_${key}_LIBDIRS "${BMS_BREW}/${formula}/lib")
  set(BMS_${key}_LIBS ${library})
endmacro()
bms_package(SDL sdl2 SDL2 SDL2)
list(APPEND BMS_SDL_INCLUDES "${BMS_BREW}/sdl2/include")
bms_package(FREETYPE freetype freetype freetype2)
bms_package(FONTCONFIG fontconfig fontconfig "")
bms_package(CURL curl curl "")
bms_package(OGG libogg ogg "")
bms_package(VORBIS libvorbis vorbis "")
bms_package(SDL_MIXER sdl2_mixer SDL2_mixer SDL2)
bms_package(OPENSSL openssl@3 "ssl;crypto" "")
bms_package(PNG libpng png "")
set(BMS_ZLIB_LIBS z)
set(BMS_EDIT_LIBS edit)
set(BMS_ICONV_LIBS iconv)

# ---------------------------------------------------------------------------
# Steamworks: libsteam_api.dylib with an @rpath id. The modules link this copy
# in the build folder; it goes into BUILD_BMS/bin only when that folder has
# no libsteam_api.dylib yet (a native one already there is kept).
# ---------------------------------------------------------------------------
if(BMS_STEAM_API)
  get_filename_component(BMS_STEAM_SOURCE "${BMS_STEAM_API}" ABSOLUTE)
  if(NOT EXISTS "${BMS_STEAM_SOURCE}")
    message(FATAL_ERROR "BMS_STEAM_API: ${BMS_STEAM_SOURCE} does not exist")
  endif()
else()
  # Valve's Steamworks redistributable for macOS (arm64 and x86_64), as packaged in the steamworks-sys crate.
  set(_crate_url https://static.crates.io/crates/steamworks-sys/steamworks-sys-0.9.0.crate)
  set(_crate_sha256 3b487041f3605bd8536079fc456c263ee6300a736b00c9bffdeec65328dbe4f3)
  set(_member steamworks-sys-0.9.0/lib/steam/redistributable_bin/osx/libsteam_api.dylib)
  set(_dylib_sha256 162b0c71e1e724582a884c95f2748cb20944a003e858c017dc6bdd10c18e1536)
  set(_folder "${CMAKE_BINARY_DIR}/steamworks")
  set(BMS_STEAM_SOURCE "${_folder}/libsteam_api.dylib")
  set(_have "")
  if(EXISTS "${BMS_STEAM_SOURCE}")
    file(SHA256 "${BMS_STEAM_SOURCE}" _have)
  endif()
  if(NOT _have STREQUAL _dylib_sha256)
    message(STATUS "Downloading the Steamworks redistributable")
    file(DOWNLOAD "${_crate_url}" "${_folder}/steamworks-sys.crate"
         EXPECTED_HASH SHA256=${_crate_sha256} STATUS _status)
    list(GET _status 0 _code)
    if(NOT _code EQUAL 0)
      message(FATAL_ERROR "Could not download ${_crate_url}. Check the connection, or set BMS_STEAM_API.")
    endif()
    file(ARCHIVE_EXTRACT INPUT "${_folder}/steamworks-sys.crate" DESTINATION "${_folder}/crate" PATTERNS "${_member}")
    file(COPY_FILE "${_folder}/crate/${_member}" "${BMS_STEAM_SOURCE}")
    file(REMOVE_RECURSE "${_folder}/crate" "${_folder}/steamworks-sys.crate")
    file(SHA256 "${BMS_STEAM_SOURCE}" _have)
    if(NOT _have STREQUAL _dylib_sha256)
      message(FATAL_ERROR "${_member} does not have the expected checksum")
    endif()
  endif()
endif()

set(BMS_STEAM_DYLIB "${CMAKE_BINARY_DIR}/steam/libsteam_api.dylib")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/steam")
file(COPY_FILE "${BMS_STEAM_SOURCE}" "${BMS_STEAM_DYLIB}" ONLY_IF_DIFFERENT)
execute_process(COMMAND install_name_tool -id @rpath/libsteam_api.dylib "${BMS_STEAM_DYLIB}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND codesign --force --sign - "${BMS_STEAM_DYLIB}" COMMAND_ERROR_IS_FATAL ANY)
if(NOT EXISTS "${BUILD_BMS}/bin/libsteam_api.dylib")
  file(MAKE_DIRECTORY "${BUILD_BMS}/bin")
  file(COPY_FILE "${BMS_STEAM_DYLIB}" "${BUILD_BMS}/bin/libsteam_api.dylib")
endif()
add_library(bms_steam_api SHARED IMPORTED)
set_target_properties(bms_steam_api PROPERTIES IMPORTED_LOCATION "${BMS_STEAM_DYLIB}")
set(BMS_STEAM_LIBS bms_steam_api)

# ---------------------------------------------------------------------------
# Qt 5.15 (BlackMesaUI): moc and rcc into build/generated/BlackMesaUI.
# ---------------------------------------------------------------------------
set(BMS_QT "")
set(BMS_QT_GEN "${CMAKE_BINARY_DIR}/generated/BlackMesaUI")
if(NOT BMS_DEDICATED)
  set(BMS_QT "${BMS_BREW}/qt@5")
  find_program(BMS_QT_MOC moc PATHS "${BMS_QT}/bin" NO_DEFAULT_PATH REQUIRED)
  find_program(BMS_QT_RCC rcc PATHS "${BMS_QT}/bin" NO_DEFAULT_PATH REQUIRED)
  execute_process(COMMAND "${BMS_QT_MOC}" -v OUTPUT_VARIABLE _moc_version ERROR_VARIABLE _moc_version)
  if(NOT _moc_version MATCHES "5\\.15\\.")
    message(FATAL_ERROR "BlackMesaUI requires Qt 5.15, found ${_moc_version}")
  endif()
  set(BMS_QT5_INCLUDES "${BMS_QT}/include")
  set(BMS_QT5_CXXFLAGS "-F${BMS_QT}/lib")
  set(BMS_QT5_LINKFLAGS "-F${BMS_QT}/lib")
  foreach(_framework QtQuick QtSvg QtQml QtNetwork QtGui QtCore)
    list(APPEND BMS_QT5_INCLUDES "${BMS_QT}/lib/${_framework}.framework/Headers")
    list(APPEND BMS_QT5_LINKFLAGS "SHELL:-framework ${_framework}")
  endforeach()

  file(MAKE_DIRECTORY "${BMS_QT_GEN}")
  add_custom_command(OUTPUT "${BMS_QT_GEN}/qrc_BlackMesaUI.cpp"
    COMMAND "${BMS_QT_RCC}" -name blit "${CMAKE_SOURCE_DIR}/blackmesaui/win32/blit.qrc" -o "${BMS_QT_GEN}/qrc_BlackMesaUI.cpp"
    DEPENDS "${CMAKE_SOURCE_DIR}/blackmesaui/win32/blit.qrc" "${CMAKE_SOURCE_DIR}/blackmesaui/win32/blit.frag"
            "${CMAKE_SOURCE_DIR}/blackmesaui/win32/blit.vert"
    VERBATIM)
endif()

# bms_moc(<header> <moc_output.cpp> <-Ddefines...>)
function(bms_moc header output)
  if(BMS_DEDICATED)
    return()
  endif()
  add_custom_command(OUTPUT "${BMS_QT_GEN}/${output}"
    COMMAND "${BMS_QT_MOC}" -f${header} ${ARGN} "${CMAKE_SOURCE_DIR}/blackmesaui/${header}" -o "${BMS_QT_GEN}/${output}"
    DEPENDS "${CMAKE_SOURCE_DIR}/blackmesaui/${header}" VERBATIM)
endfunction()

# ---------------------------------------------------------------------------
# Crypto++ 5.6.1. common/crypto.cpp includes the vendored 5.6.1 headers; newer
# packaged releases changed class layouts, so this release is built here.
# ---------------------------------------------------------------------------
set(BMS_CRYPTOPP_SOURCES
  3way.cpp
  adler32.cpp
  algebra.cpp
  algparam.cpp
  arc4.cpp
  asn.cpp
  authenc.cpp
  base32.cpp
  base64.cpp
  basecode.cpp
  bfinit.cpp
  blowfish.cpp
  blumshub.cpp
  camellia.cpp
  cast.cpp
  casts.cpp
  cbcmac.cpp
  ccm.cpp
  channels.cpp
  cmac.cpp
  cpu.cpp
  crc.cpp
  cryptlib.cpp
  default.cpp
  des.cpp
  dessp.cpp
  dh.cpp
  dh2.cpp
  dll.cpp
  dsa.cpp
  eax.cpp
  ec2n.cpp
  eccrypto.cpp
  ecp.cpp
  elgamal.cpp
  emsa2.cpp
  eprecomp.cpp
  esign.cpp
  files.cpp
  filters.cpp
  fips140.cpp
  fipstest.cpp
  gcm.cpp
  gf256.cpp
  gf2_32.cpp
  gf2n.cpp
  gfpcrypt.cpp
  gost.cpp
  gzip.cpp
  hex.cpp
  hmac.cpp
  hrtimer.cpp
  ida.cpp
  idea.cpp
  integer.cpp
  iterhash.cpp
  luc.cpp
  mars.cpp
  marss.cpp
  md2.cpp
  md4.cpp
  md5.cpp
  misc.cpp
  modes.cpp
  mqueue.cpp
  mqv.cpp
  nbtheory.cpp
  network.cpp
  oaep.cpp
  osrng.cpp
  panama.cpp
  pch.cpp
  pkcspad.cpp
  polynomi.cpp
  pssr.cpp
  pubkey.cpp
  queue.cpp
  rabin.cpp
  randpool.cpp
  rc2.cpp
  rc5.cpp
  rc6.cpp
  rdtables.cpp
  rijndael.cpp
  ripemd.cpp
  rng.cpp
  rsa.cpp
  rw.cpp
  safer.cpp
  salsa.cpp
  seal.cpp
  seed.cpp
  serpent.cpp
  sha.cpp
  shacal2.cpp
  shark.cpp
  sharkbox.cpp
  simple.cpp
  skipjack.cpp
  socketft.cpp
  sosemanuk.cpp
  square.cpp
  squaretb.cpp
  strciphr.cpp
  tea.cpp
  tftables.cpp
  tiger.cpp
  tigertab.cpp
  trdlocal.cpp
  ttmac.cpp
  twofish.cpp
  vmac.cpp
  wait.cpp
  wake.cpp
  whrlpool.cpp
  winpipes.cpp
  xtr.cpp
  xtrcrypt.cpp
  zdeflate.cpp
  zinflate.cpp
  zlib.cpp
)
list(TRANSFORM BMS_CRYPTOPP_SOURCES PREPEND "${CMAKE_SOURCE_DIR}/external/crypto++-5.61/")
add_library(darwin_cryptopp STATIC ${BMS_CRYPTOPP_SOURCES})
set_target_properties(darwin_cryptopp PROPERTIES OUTPUT_NAME cryptopp ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
target_compile_definitions(darwin_cryptopp PRIVATE NDEBUG)
target_compile_options(darwin_cryptopp PRIVATE -w)

# ---------------------------------------------------------------------------
# bms_project(<name> stlib|shlib|program game|server <dir> <output>
#             DEFINES.. INCLUDES.. PACKAGES.. FRAMEWORKS.. LINKS.. FLAGS..
#             CXXFLAGS.. LINKFLAGS.. ADDITIONS.. SOURCES..)
# Paths are relative to <dir>. FLAGS go to C and C++, CXXFLAGS to C++ only.
# LINKS are the projects linked in, in order. ADDITIONS are macOS sources that
# are skipped (with a warning) while the tree does not have them yet.
# With BMS_DEDICATED only the server projects are built.
# ---------------------------------------------------------------------------
function(bms_project name kind build dir output)
  cmake_parse_arguments(P "" ""
    "DEFINES;INCLUDES;PACKAGES;FRAMEWORKS;LINKS;FLAGS;CXXFLAGS;LINKFLAGS;ADDITIONS;SOURCES" ${ARGN})
  if(BMS_DEDICATED AND NOT build STREQUAL "server")
    return()
  endif()
  set(base "${CMAKE_SOURCE_DIR}/${dir}")

  set(sources)
  foreach(source IN LISTS P_SOURCES)
    if(IS_ABSOLUTE "${source}")
      list(APPEND sources "${source}")
    elseif(EXISTS "${base}/${source}")
      list(APPEND sources "${base}/${source}")
    else()
      message(FATAL_ERROR "${name}: missing source ${dir}/${source}")
    endif()
  endforeach()
  foreach(source IN LISTS P_ADDITIONS)
    if(EXISTS "${base}/${source}")
      list(APPEND sources "${base}/${source}")
    else()
      message(WARNING "${name}: pending source ${dir}/${source}")
    endif()
  endforeach()

  # projects.json outputs are game/...; game/ is BUILD_BMS.
  get_filename_component(out_dir "${output}" DIRECTORY)
  get_filename_component(out_name "${output}" NAME)
  string(REGEX REPLACE "^game/?" "${BUILD_BMS}/" out_dir "${out_dir}")
  if(kind STREQUAL "stlib")
    add_library(${name} STATIC ${sources})
    set_target_properties(${name} PROPERTIES OUTPUT_NAME ${out_name}
      ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
  elseif(kind STREQUAL "shlib")
    add_library(${name} SHARED ${sources})
    set_target_properties(${name} PROPERTIES PREFIX "" SUFFIX ".so" OUTPUT_NAME ${out_name}
      LIBRARY_OUTPUT_DIRECTORY "${out_dir}"
      INSTALL_NAME_DIR "@rpath" BUILD_WITH_INSTALL_NAME_DIR ON DEFINE_SYMBOL "")
  else()
    add_executable(${name} ${sources})
    set_target_properties(${name} PROPERTIES OUTPUT_NAME ${out_name}
      RUNTIME_OUTPUT_DIRECTORY "${out_dir}")
  endif()

  # makefile_base_posix.mak's per-project defines; _DLL_EXT is added per project.
  target_compile_definitions(${name} PRIVATE ${P_DEFINES})

  set(includes)
  foreach(path IN LISTS P_INCLUDES)
    if(IS_ABSOLUTE "${path}")
      list(APPEND includes "${path}")
    else()
      list(APPEND includes "${base}/${path}")
    endif()
  endforeach()

  set(cxx_only ${P_CXXFLAGS})
  set(libdirs)
  set(libs)
  set(linkflags)
  foreach(package IN LISTS P_PACKAGES)
    list(APPEND includes ${BMS_${package}_INCLUDES})
    list(APPEND libdirs ${BMS_${package}_LIBDIRS})
    list(APPEND libs ${BMS_${package}_LIBS})
    list(APPEND cxx_only ${BMS_${package}_CXXFLAGS})
    list(APPEND linkflags ${BMS_${package}_LINKFLAGS})
  endforeach()
  list(TRANSFORM cxx_only REPLACE "^(.+)$" "$<$<COMPILE_LANGUAGE:CXX,OBJCXX>:\\1>")
  target_include_directories(${name} PRIVATE ${includes})
  target_compile_options(${name} PRIVATE ${P_FLAGS} ${cxx_only})

  if(NOT kind STREQUAL "stlib")
    list(APPEND linkflags -Wl,-rpath,@executable_path/bin -Wl,-rpath,@loader_path)
    if(output MATCHES "^game/bms/bin/")
      list(APPEND linkflags -Wl,-rpath,@loader_path/../../bin)
    endif()
    list(APPEND linkflags ${P_LINKFLAGS})
    foreach(framework IN LISTS P_FRAMEWORKS)
      list(APPEND linkflags "SHELL:-framework ${framework}")
    endforeach()
    target_link_options(${name} PRIVATE ${linkflags})
    target_link_directories(${name} PRIVATE ${libdirs})
    target_link_libraries(${name} PRIVATE ${P_LINKS} ${libs})
  endif()
endfunction()

# ---------------------------------------------------------------------------
# Projects (projects.json, plus the Metal renderer: libtometal and
# shaderapimetal, which is shaderapidx9 built a second time on tometal).
# ---------------------------------------------------------------------------
# interfaces (interfaces_linux32.mak)
bms_project(interfaces stlib game interfaces lib/interfaces
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      interfaces.cpp)

# interfaces_srv (interfaces_linux32_srv.mak)
bms_project(interfaces_srv stlib server interfaces lib/interfaces_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    FLAGS
      -fvisibility=hidden
    SOURCES
      interfaces.cpp)

# tier1 (tier1_linux32.mak)
bms_project(tier1 stlib game tier1 lib/tier1
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      TIER1_STATIC_LIB VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../utils/lzma/C/LzmaDec.c
      bitbuf.cpp
      byteswap.cpp
      characterset.cpp
      checksum_crc.cpp
      checksum_md5.cpp
      checksum_sha1.cpp
      commandbuffer.cpp
      convar.cpp
      datamanager.cpp
      diff.cpp
      exprevaluator.cpp
      generichash.cpp
      ilocalize.cpp
      interface.cpp
      KeyValues.cpp
      keyvaluesjson.cpp
      kvpacker.cpp
      lzmaDecoder.cpp
      lzss.cpp
      mempool.cpp
      memstack.cpp
      NetAdr.cpp
      newbitbuf.cpp
      pathmatch.cpp
      processor_detect_linux.cpp
      qsort_s.cpp
      rangecheckedvar.cpp
      reliabletimer.cpp
      snappy-sinksource.cpp
      snappy-stubs-internal.cpp
      snappy.cpp
      sparsematrix.cpp
      splitstring.cpp
      stringpool.cpp
      strtools.cpp
      strtools_unicode.cpp
      tier1.cpp
      tokenreader.cpp
      uniqueid.cpp
      utlbinaryblock.cpp
      utlbuffer.cpp
      utlbufferutil.cpp
      utlstring.cpp
      utlsymbol.cpp)

# tier1_srv (tier1_linux32_srv.mak)
bms_project(tier1_srv stlib server tier1 lib/tier1_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      TIER1_STATIC_LIB VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../utils/lzma/C/LzmaDec.c
      bitbuf.cpp
      byteswap.cpp
      characterset.cpp
      checksum_crc.cpp
      checksum_md5.cpp
      checksum_sha1.cpp
      commandbuffer.cpp
      convar.cpp
      datamanager.cpp
      diff.cpp
      exprevaluator.cpp
      generichash.cpp
      ilocalize.cpp
      interface.cpp
      KeyValues.cpp
      keyvaluesjson.cpp
      kvpacker.cpp
      lzmaDecoder.cpp
      lzss.cpp
      mempool.cpp
      memstack.cpp
      NetAdr.cpp
      newbitbuf.cpp
      pathmatch.cpp
      processor_detect_linux.cpp
      qsort_s.cpp
      rangecheckedvar.cpp
      reliabletimer.cpp
      snappy-sinksource.cpp
      snappy-stubs-internal.cpp
      snappy.cpp
      sparsematrix.cpp
      splitstring.cpp
      stringpool.cpp
      strtools.cpp
      strtools_unicode.cpp
      tier1.cpp
      tokenreader.cpp
      uniqueid.cpp
      utlbinaryblock.cpp
      utlbuffer.cpp
      utlbufferutil.cpp
      utlstring.cpp
      utlsymbol.cpp)

# vpklib (vpklib_linux32.mak)
bms_project(vpklib stlib game vpklib lib/vpklib
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../external ../external/crypto++-5.6.3 ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    ADDITIONS
      vpkprefetch_osx.cpp
    SOURCES
      ../common/crypto.cpp
      ../common/simplebitstring.cpp
      packedstore.cpp)

# tier2 (tier2_linux32.mak)
bms_project(tier2 stlib game tier2 lib/tier2
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../public/tier2 ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/map_utils.cpp
      ../public/materialsystem/MaterialSystemUtil.cpp
      beamsegdraw.cpp
      camerautils.cpp
      defaultfilesystem.cpp
      dmconnect.cpp
      fileutils.cpp
      keybindings.cpp
      keyvaluesmacros.cpp
      meshutils.cpp
      p4helpers.cpp
      renderutils.cpp
      riff.cpp
      soundutils.cpp
      tier2.cpp
      util_init.cpp
      utlstreambuffer.cpp
      vconfig.cpp)

# replay_common (replay_common_linux32.mak)
bms_project(replay_common stlib game replay/common lib/replay_common
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      basereplayserializeable.cpp
      performance.cpp
      replay.cpp
      replaylib.cpp
      replaytime.cpp
      replayutils.cpp
      screenshot.cpp)

# appframework (appframework_linux32.mak)
bms_project(appframework stlib game appframework lib/appframework
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    FRAMEWORKS
      AppKit IOKit CoreVideo
    FLAGS
      -fvisibility=hidden
    ADDITIONS
      glmrendererinfo_osx.mm
      displaysync_osx.cpp
      cocoamgr.mm
      sdlwindow_osx.mm
    SOURCES
      ../public/filesystem_init.cpp
      AppSystemGroup.cpp
      posixapp.cpp
      sdlmgr.cpp)

# bitmap (bitmap_linux32.mak)
bms_project(bitmap stlib game bitmap lib/bitmap
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../thirdparty/stb ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      bitmap.cpp
      colorconversion.cpp
      float_bm.cpp
      float_bm2.cpp
      float_bm3.cpp
      float_bm_bilateral_filter.cpp
      float_cube.cpp
      ImageByteSwap.cpp
      imageformat.cpp
      psd.cpp
      resample.cpp
      tgaloader.cpp
      tgawriter.cpp)

# bzip2 (bzip2_linux32.mak)
bms_project(bzip2 stlib game utils/bzip2 lib/bzip2
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      blocksort.c
      bzip2.c
      bzlib.c
      compress.c
      crctable.c
      decompress.c
      huffman.c
      randtable.c)

# libjpeg (jpeglib_linux32.mak)
bms_project(libjpeg stlib game utils/jpeglib lib/jpeg
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      STRICT VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../../public/jpeglib . ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      jaricom.c
      jcapimin.c
      jcapistd.c
      jcarith.c
      jccoefct.c
      jccolor.c
      jcdctmgr.c
      jchuff.c
      jcinit.c
      jcmainct.c
      jcmarker.c
      jcmaster.c
      jcomapi.c
      jcparam.c
      jcprepct.c
      jcsample.c
      jctrans.c
      jdapimin.c
      jdapistd.c
      jdarith.c
      jdatadst.c
      jdatasrc.c
      jdcoefct.c
      jdcolor.c
      jddctmgr.c
      jdhuff.c
      jdinput.c
      jdmainct.c
      jdmarker.c
      jdmaster.c
      jdmerge.c
      jdpostct.c
      jdsample.c
      jdtrans.c
      jerror.c
      jfdctflt.c
      jfdctfst.c
      jfdctint.c
      jidctflt.c
      jidctfst.c
      jidctint.c
      jmemmgr.c
      jmemnobs.c
      jquant1.c
      jquant2.c
      jutils.c)

# dmxloader (dmxloader_linux32.mak)
bms_project(dmxloader stlib game dmxloader lib/dmxloader
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      DMXLOADER_LIB VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      dmxattribute.cpp
      dmxelement.cpp
      dmxloader.cpp
      dmxloadertext.cpp
      dmxserializationdictionary.cpp)

# mathlib (mathlib_linux32.mak)
bms_project(mathlib stlib game mathlib lib/mathlib
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      MATHLIB_LIB VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../public/mathlib ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      3dnow.cpp
      almostequal.cpp
      anorms.cpp
      bumpvects.cpp
      camera.cpp
      color_conversion.cpp
      halton.cpp
      IceKey.cpp
      imagequant.cpp
      lightdesc.cpp
      mathlib_base.cpp
      polyhedron.cpp
      powsse.cpp
      quantize.cpp
      randsse.cpp
      simdvectormatrix.cpp
      sparse_convolution_noise.cpp
      spherical.cpp
      sse.cpp
      sseconst.cpp
      ssenoise.cpp
      vector.cpp
      vmatrix.cpp
      volumeculler.cpp)

# matsys_controls (matsys_controls_linux32.mak)
bms_project(matsys_controls stlib game vgui2/matsys_controls lib/matsys_controls
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      assetpicker.cpp
      baseassetpicker.cpp
      colorpickerpanel.cpp
      curveeditorpanel.cpp
      gamefiletreeview.cpp
      manipulator.cpp
      matsyscontrols.cpp
      mdlpanel.cpp
      mdlpicker.cpp
      mdlsequencepicker.cpp
      picker.cpp
      potterywheelpanel.cpp
      proceduraltexturepanel.cpp
      QCGenerator.cpp
      sequencepicker.cpp
      tgapreviewpanel.cpp
      vmtpanel.cpp
      vmtpicker.cpp
      vmtpreviewpanel.cpp
      vtfpicker.cpp
      vtfpreviewpanel.cpp)

# tier3 (tier3_linux32.mak)
bms_project(tier3 stlib game tier3 lib/tier3
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      choreoutils.cpp
      mdlutils.cpp
      scenetokenprocessor.cpp
      studiohdrstub.cpp
      tier3.cpp)

# vtf (vtf_linux32.mak)
bms_project(vtf stlib game vtf lib/vtf
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      convert_x360.cpp
      vtf.cpp)

# vgui_controls (vgui_controls_linux32.mak)
bms_project(vgui_controls stlib game vgui2/vgui_controls lib/vgui_controls
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      generated_proto ../../thirdparty/protobuf-2.6.1/src ../../thirdparty ../../thirdparty/cef
      generated_proto ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/filesystem_helpers.cpp
      ../../vgui2/src/vgui_key_translation.cpp
      AnalogBar.cpp
      AnimatingImagePanel.cpp
      AnimationController.cpp
      BitmapImagePanel.cpp
      BuildFactoryHelper.cpp
      BuildGroup.cpp
      BuildModeDialog.cpp
      Button.cpp
      CheckButton.cpp
      CheckButtonList.cpp
      CircularProgressBar.cpp
      ComboBox.cpp
      consoledialog.cpp
      ControllerMap.cpp
      controls.cpp
      CvarToggleCheckButton.cpp
      DirectorySelectDialog.cpp
      Divider.cpp
      EditablePanel.cpp
      ExpandButton.cpp
      FileOpenDialog.cpp
      FileOpenStateMachine.cpp
      FocusNavGroup.cpp
      Frame.cpp
      GraphPanel.cpp
      HTML.cpp
      Image.cpp
      ImageList.cpp
      ImagePanel.cpp
      InputDialog.cpp
      KeyBindingHelpDialog.cpp
      KeyBoardEditorDialog.cpp
      KeyRepeat.cpp
      Label.cpp
      ListPanel.cpp
      ListViewItem.cpp
      ListViewPanel.cpp
      Menu.cpp
      MenuBar.cpp
      MenuButton.cpp
      MenuItem.cpp
      MessageBox.cpp
      MessageDialog.cpp
      Panel.cpp
      PanelListPanel.cpp
      PerforceFileExplorer.cpp
      PerforceFileList.cpp
      perforcefilelistframe.cpp
      ProgressBar.cpp
      ProgressBox.cpp
      PropertyDialog.cpp
      PropertyPage.cpp
      PropertySheet.cpp
      QueryBox.cpp
      QueuePanel.cpp
      RadioButton.cpp
      RichText.cpp
      RotatingProgressBar.cpp
      savedocumentquery.cpp
      ScalableImagePanel.cpp
      ScrollableEditablePanel.cpp
      ScrollBar.cpp
      ScrollBarSlider.cpp
      SectionedListPanel.cpp
      Slider.cpp
      Splitter.cpp
      StaticImage.cpp
      subrectimage.cpp
      TextEntry.cpp
      TextImage.cpp
      ToggleButton.cpp
      Tooltip.cpp
      ToolWindow.cpp
      TreeView.cpp
      TreeViewListControl.cpp
      URLLabel.cpp
      WizardPanel.cpp
      WizardSubPanel.cpp)

# replay_common_srv (replay_common_linux32_srv.mak)
bms_project(replay_common_srv stlib server replay/common lib/replay_common_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
    FLAGS
      -fvisibility=hidden
    SOURCES
      basereplayserializeable.cpp
      performance.cpp
      replay.cpp
      replaylib.cpp
      replaytime.cpp
      replayutils.cpp
      screenshot.cpp)

# appframework_srv (appframework_linux32_srv.mak)
bms_project(appframework_srv stlib server appframework lib/appframework_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    FRAMEWORKS
      AppKit IOKit CoreVideo
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/filesystem_init.cpp
      AppSystemGroup.cpp
      posixapp.cpp)

# bitmap_srv (bitmap_linux32_srv.mak)
bms_project(bitmap_srv stlib server bitmap lib/bitmap_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../thirdparty/stb
    FLAGS
      -fvisibility=hidden
    SOURCES
      bitmap.cpp
      colorconversion.cpp
      float_bm.cpp
      float_bm2.cpp
      float_bm3.cpp
      float_bm_bilateral_filter.cpp
      float_cube.cpp
      ImageByteSwap.cpp
      imageformat.cpp
      psd.cpp
      resample.cpp
      tgaloader.cpp
      tgawriter.cpp)

# bzip2_srv (bzip2_linux32_srv.mak)
bms_project(bzip2_srv stlib server utils/bzip2 lib/bzip2_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
    FLAGS
      -fvisibility=hidden
    SOURCES
      blocksort.c
      bzip2.c
      bzlib.c
      compress.c
      crctable.c
      decompress.c
      huffman.c
      randtable.c)

# dmxloader_srv (dmxloader_linux32_srv.mak)
bms_project(dmxloader_srv stlib server dmxloader lib/dmxloader_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      DMXLOADER_LIB VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    FLAGS
      -fvisibility=hidden
    SOURCES
      dmxattribute.cpp
      dmxelement.cpp
      dmxloader.cpp
      dmxloadertext.cpp
      dmxserializationdictionary.cpp)

# mathlib_srv (mathlib_linux32_srv.mak)
bms_project(mathlib_srv stlib server mathlib lib/mathlib_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      MATHLIB_LIB VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../public/mathlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      3dnow.cpp
      almostequal.cpp
      anorms.cpp
      bumpvects.cpp
      camera.cpp
      color_conversion.cpp
      halton.cpp
      IceKey.cpp
      imagequant.cpp
      lightdesc.cpp
      mathlib_base.cpp
      polyhedron.cpp
      powsse.cpp
      quantize.cpp
      randsse.cpp
      simdvectormatrix.cpp
      sparse_convolution_noise.cpp
      spherical.cpp
      sse.cpp
      sseconst.cpp
      ssenoise.cpp
      vector.cpp
      vmatrix.cpp
      volumeculler.cpp)

# tier2_srv (tier2_linux32_srv.mak)
bms_project(tier2_srv stlib server tier2 lib/tier2_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../public/tier2
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/map_utils.cpp
      ../public/materialsystem/MaterialSystemUtil.cpp
      beamsegdraw.cpp
      camerautils.cpp
      defaultfilesystem.cpp
      dmconnect.cpp
      fileutils.cpp
      keybindings.cpp
      keyvaluesmacros.cpp
      meshutils.cpp
      p4helpers.cpp
      renderutils.cpp
      riff.cpp
      soundutils.cpp
      tier2.cpp
      util_init.cpp
      utlstreambuffer.cpp
      vconfig.cpp)

# tier3_srv (tier3_linux32_srv.mak)
bms_project(tier3_srv stlib server tier3 lib/tier3_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    FLAGS
      -fvisibility=hidden
    SOURCES
      choreoutils.cpp
      mdlutils.cpp
      scenetokenprocessor.cpp
      studiohdrstub.cpp
      tier3.cpp)

# vtf_srv (vtf_linux32_srv.mak)
bms_project(vtf_srv stlib server vtf lib/vtf_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    FLAGS
      -fvisibility=hidden
    SOURCES
      convert_x360.cpp
      vtf.cpp)

# vpklib_srv (vpklib_linux32_srv.mak)
bms_project(vpklib_srv stlib server vpklib lib/vpklib_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../external ../external/crypto++-5.6.3
    FLAGS
      -fvisibility=hidden
    ADDITIONS
      vpkprefetch_osx.cpp
    SOURCES
      ../common/crypto.cpp
      ../common/simplebitstring.cpp
      packedstore.cpp)

# shaderlib (shaderlib_linux32.mak)
bms_project(shaderlib stlib game materialsystem/shaderlib lib/shaderlib
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      FAST_MATERIALVAR_ACCESS VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../ ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      BaseShader.cpp
      ShaderDLL.cpp
      shaderlib_cvar.cpp)

# shaderlib_srv (shaderlib_linux32_srv.mak)
bms_project(shaderlib_srv stlib server materialsystem/shaderlib lib/shaderlib_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      FAST_MATERIALVAR_ACCESS VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../
    FLAGS
      -fvisibility=hidden
    SOURCES
      BaseShader.cpp
      ShaderDLL.cpp
      shaderlib_cvar.cpp)

# havana_constraints (havana_constraints_linux32.mak)
bms_project(havana_constraints stlib game ivp/havana lib/havana_constraints
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPHYSICS_EXPORTS HAVANA_CONSTRAINTS HAVOK_MOPP IVP_VERSION_SDK
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../../ivp/ivp_intern ../../ivp/ivp_collision ../../ivp/ivp_physics ../../ivp/ivp_surface_manager
      ../../ivp/ivp_utility ../../ivp/ivp_controller ../../ivp/ivp_compact_builder ../../ivp/havana/havok
      ../../ivp/havana ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../ivp/havana/havok/hk_physics/constraint/ball_socket/ball_socket_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/breakable_constraint/breakable_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/fixed/fixed_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/hinge/hinge_bp_builder.cpp
      ../../ivp/havana/havok/hk_physics/constraint/hinge/hinge_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/limited_ball_socket/limited_ball_socket_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/local_constraint_system/local_constraint_system.cpp
      ../../ivp/havana/havok/hk_physics/constraint/prismatic/prismatic_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/pulley/pulley_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/ragdoll/ragdoll_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/ragdoll/ragdoll_constraint_bp_builder.cpp
      ../../ivp/havana/havok/hk_physics/constraint/stiff_spring/stiff_spring_constraint.cpp
      ../../ivp/havana/havok/hk_physics/core/rigid_body_core.cpp
      ../../ivp/havana/havok/hk_physics/effector/rigid_body_binary_effector.cpp)

# hk_base (hk_base_linux32.mak)
bms_project(hk_base stlib game ivp/havana/havok/hk_base lib/hk_base
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPHYSICS_EXPORTS HAVANA_CONSTRAINTS HAVOK_MOPP VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../../../../common ../../../../public ../../../../public/tier0 ../../../../public/tier1
      ../../../../ivp/havana/havok ../../../../ivp/havana ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      array/array.cpp
      base_types.cpp
      console.cpp
      hash/hash.cpp
      id_server/id_server.cpp
      memory/memory.cpp
      memory/memory_util.cpp
      stopwatch/stopwatch.cpp
      string/string.cpp)

# hk_math (hk_math_linux32.mak)
bms_project(hk_math stlib game ivp/havana/havok/hk_math lib/hk_math
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPHYSICS_EXPORTS HAVANA_CONSTRAINTS HAVOK_MOPP VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../../../../common ../../../../public ../../../../public/tier0 ../../../../public/tier1
      ../../../../ivp/havana/havok ../../../../ivp/havana ../../../../ivp/ivp_utility ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      densematrix.cpp
      densematrix_util.cpp
      eulerangles.cpp
      gauss_elimination/gauss_elimination.cpp
      incr_lu/incr_lu.cpp
      lcp/lcp_solver.cpp
      math.cpp
      matrix3.cpp
      odesolve.cpp
      plane.cpp
      quaternion/quaternion.cpp
      quaternion/quaternion_util.cpp
      rotation.cpp
      spatial_matrix.cpp
      spatial_vector.cpp
      transform.cpp
      vector3/vector3.cpp
      vector3/vector3_util.cpp)

# ivp_compactbuilder (ivp_compactbuilder_linux32.mak)
bms_project(ivp_compactbuilder stlib game ivp/ivp_compact_builder lib/ivp_compactbuilder
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      IVP_VERSION_SDK HAVOK_MOPP VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../../ivp/ivp_intern ../../ivp/ivp_collision ../../ivp/ivp_physics ../../ivp/ivp_surface_manager
      ../../ivp/ivp_utility ../../ivp/ivp_controller ../../ivp/ivp_compact_builder ../../ivp/havana/havok
      ../../ivp/havana ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../ivp/ivp_compact_builder/3dsimport_co.cxx
      ../../ivp/ivp_compact_builder/geompack_cutfac.cxx
      ../../ivp/ivp_compact_builder/geompack_cvdec3.cxx
      ../../ivp/ivp_compact_builder/geompack_drdec3.cxx
      ../../ivp/ivp_compact_builder/geompack_dsphdc.cxx
      ../../ivp/ivp_compact_builder/geompack_edght.cxx
      ../../ivp/ivp_compact_builder/geompack_initcb.cxx
      ../../ivp/ivp_compact_builder/geompack_insed3.cxx
      ../../ivp/ivp_compact_builder/geompack_insfac.cxx
      ../../ivp/ivp_compact_builder/geompack_insvr3.cxx
      ../../ivp/ivp_compact_builder/geompack_prime.cxx
      ../../ivp/ivp_compact_builder/geompack_ptpolg.cxx
      ../../ivp/ivp_compact_builder/geompack_resedg.cxx
      ../../ivp/ivp_compact_builder/ivp_compact_ledge_gen.cxx
      ../../ivp/ivp_compact_builder/ivp_compact_modify.cxx
      ../../ivp/ivp_compact_builder/ivp_compact_recursive.cxx
      ../../ivp/ivp_compact_builder/ivp_convex_decompositor.cxx
      ../../ivp/ivp_compact_builder/ivp_halfspacesoup.cxx
      ../../ivp/ivp_compact_builder/ivp_i_fpoint_vhash.cxx
      ../../ivp/ivp_compact_builder/ivp_i_point_vhash.cxx
      ../../ivp/ivp_compact_builder/ivp_object_polygon_tetra.cxx
      ../../ivp/ivp_compact_builder/ivp_rot_inertia_solver.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_halfspacesoup.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_ledge_soup.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_pointsoup.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_polygon_convex.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_polyhdrn_cncv.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_q12.cxx
      ../../ivp/ivp_compact_builder/ivp_templates_intern.cxx
      ../../ivp/ivp_compact_builder/ivp_tetra_intrude.cxx
      ../../ivp/ivp_compact_builder/ivv_cluster_min_hash.cxx
      ../../ivp/ivp_compact_builder/qhull.cxx
      ../../ivp/ivp_compact_builder/qhull_geom.cxx
      ../../ivp/ivp_compact_builder/qhull_geom2.cxx
      ../../ivp/ivp_compact_builder/qhull_global.cxx
      ../../ivp/ivp_compact_builder/qhull_io.cxx
      ../../ivp/ivp_compact_builder/qhull_mem.cxx
      ../../ivp/ivp_compact_builder/qhull_merge.cxx
      ../../ivp/ivp_compact_builder/qhull_poly.cxx
      ../../ivp/ivp_compact_builder/qhull_poly2.cxx
      ../../ivp/ivp_compact_builder/qhull_qset.cxx
      ../../ivp/ivp_compact_builder/qhull_stat.cxx
      ../../ivp/ivp_compact_builder/qhull_user.cxx)

# ivp_physics (ivp_physics_linux32.mak)
bms_project(ivp_physics stlib game ivp/ivp_physics lib/ivp_physics
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPHYSICS_EXPORTS IVP_VERSION_SDK HAVANA_CONSTRAINTS HAVOK_MOPP
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../../ivp/ivp_intern ../../ivp/ivp_collision ../../ivp/ivp_physics ../../ivp/ivp_surface_manager
      ../../ivp/ivp_utility ../../ivp/ivp_controller ../../ivp/ivp_compact_builder ../../ivp/havana/havok
      ../../ivp/havana ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    CXXFLAGS
      "SHELL:-include alloca.h"
    SOURCES
      ../../ivp/ivp_collision/ivp_3d_solver.cxx
      ../../ivp/ivp_collision/ivp_clustering_longrange.cxx
      ../../ivp/ivp_collision/ivp_clustering_lrange_hash.cxx
      ../../ivp/ivp_collision/ivp_clustering_visualizer.cxx
      ../../ivp/ivp_collision/ivp_clustering_visual_hash.cxx
      ../../ivp/ivp_collision/ivp_collision_filter.cxx
      ../../ivp/ivp_collision/ivp_coll_del_root_mindist.cxx
      ../../ivp/ivp_collision/ivp_compact_ledge.cxx
      ../../ivp/ivp_collision/ivp_compact_ledge_solver.cxx
      ../../ivp/ivp_collision/ivp_i_collision_vhash.cxx
      ../../ivp/ivp_collision/ivp_mindist.cxx
      ../../ivp/ivp_collision/ivp_mindist_debug.cxx
      ../../ivp/ivp_collision/ivp_mindist_event.cxx
      ../../ivp/ivp_collision/ivp_mindist_mcases.cxx
      ../../ivp/ivp_collision/ivp_mindist_minimize.cxx
      ../../ivp/ivp_collision/ivp_mindist_recursive.cxx
      ../../ivp/ivp_collision/ivp_oo_watcher.cxx
      ../../ivp/ivp_collision/ivp_range_manager.cxx
      ../../ivp/ivp_collision/ivp_ray_solver.cxx
      ../../ivp/ivp_controller/ivp_actuator.cxx
      ../../ivp/ivp_controller/ivp_actuator_spring.cxx
      ../../ivp/ivp_controller/ivp_buoyancy_solver.cxx
      ../../ivp/ivp_controller/ivp_car_system.cxx
      ../../ivp/ivp_controller/ivp_constraint.cxx
      ../../ivp/ivp_controller/ivp_constraint_car.cxx
      ../../ivp/ivp_controller/ivp_constraint_fixed_keyed.cxx
      ../../ivp/ivp_controller/ivp_constraint_local.cxx
      ../../ivp/ivp_controller/ivp_controller_airboat.cpp
      ../../ivp/ivp_controller/ivp_controller_buoyancy.cxx
      ../../ivp/ivp_controller/ivp_controller_floating.cxx
      ../../ivp/ivp_controller/ivp_controller_motion.cxx
      ../../ivp/ivp_controller/ivp_controller_raycast_car.cxx
      ../../ivp/ivp_controller/ivp_controller_stiff_spring.cxx
      ../../ivp/ivp_controller/ivp_controller_world_frict.cxx
      ../../ivp/ivp_controller/ivp_forcefield.cxx
      ../../ivp/ivp_controller/ivp_multidimensional_interp.cxx
      ../../ivp/ivp_controller/ivp_template_constraint.cxx
      ../../ivp/ivp_intern/ivp_ball.cxx
      ../../ivp/ivp_intern/ivp_calc_next_psi_solver.cxx
      ../../ivp/ivp_intern/ivp_controller_phantom.cxx
      ../../ivp/ivp_intern/ivp_core.cxx
      ../../ivp/ivp_intern/ivp_environment.cxx
      ../../ivp/ivp_intern/ivp_friction.cxx
      ../../ivp/ivp_intern/ivp_friction_gaps.cxx
      ../../ivp/ivp_intern/ivp_great_matrix.cxx
      ../../ivp/ivp_intern/ivp_hull_manager.cxx
      ../../ivp/ivp_intern/ivp_impact.cxx
      ../../ivp/ivp_intern/ivp_i_friction_hash.cxx
      ../../ivp/ivp_intern/ivp_i_object_vhash.cxx
      ../../ivp/ivp_intern/ivp_merge_core.cxx
      ../../ivp/ivp_intern/ivp_mindist_friction.cxx
      ../../ivp/ivp_intern/ivp_object.cxx
      ../../ivp/ivp_intern/ivp_object_attach.cxx
      ../../ivp/ivp_intern/ivp_physic.cxx
      ../../ivp/ivp_intern/ivp_physic_private.cxx
      ../../ivp/ivp_intern/ivp_polygon.cxx
      ../../ivp/ivp_intern/ivp_sim_unit.cxx
      ../../ivp/ivp_intern/ivp_solver_core_reaction.cxx
      ../../ivp/ivp_intern/ivp_time.cxx
      ../../ivp/ivp_physics/ivp_anomaly_manager.cxx
      ../../ivp/ivp_physics/ivp_betterdebugmanager.cxx
      ../../ivp/ivp_physics/ivp_betterstatisticsmanager.cxx
      ../../ivp/ivp_physics/ivp_cache_object.cxx
      ../../ivp/ivp_physics/ivp_liquid_surface_descript.cxx
      ../../ivp/ivp_physics/ivp_material.cxx
      ../../ivp/ivp_physics/ivp_performancecounter.cxx
      ../../ivp/ivp_physics/ivp_stat_manager_cback_con.cxx
      ../../ivp/ivp_physics/ivp_surface_manager.cxx
      ../../ivp/ivp_physics/ivp_templates.cxx
      ../../ivp/ivp_surface_manager/ivp_compact_surface.cxx
      ../../ivp/ivp_surface_manager/ivp_gridbuild_array.cxx
      ../../ivp/ivp_surface_manager/ivp_surman_grid.cxx
      ../../ivp/ivp_surface_manager/ivp_surman_polygon.cxx
      ../../ivp/ivp_utility/ivu_active_value.cxx
      ../../ivp/ivp_utility/ivu_bigvector.cxx
      ../../ivp/ivp_utility/ivu_geometry.cxx
      ../../ivp/ivp_utility/ivu_hash.cxx
      ../../ivp/ivp_utility/ivu_linear.cxx
      ../../ivp/ivp_utility/ivu_memory.cxx
      ../../ivp/ivp_utility/ivu_min_hash.cxx
      ../../ivp/ivp_utility/ivu_min_list.cxx
      ../../ivp/ivp_utility/ivu_os_dep.cxx
      ../../ivp/ivp_utility/ivu_quat.cxx
      ../../ivp/ivp_utility/ivu_string.cxx
      ../../ivp/ivp_utility/ivu_types.cxx
      ../../ivp/ivp_utility/ivu_vector.cxx
      ../../ivp/ivp_utility/ivu_vhash.cxx)

# havana_constraints_srv (havana_constraints_linux32_srv.mak)
bms_project(havana_constraints_srv stlib server ivp/havana lib/havana_constraints_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPHYSICS_EXPORTS HAVANA_CONSTRAINTS HAVOK_MOPP IVP_VERSION_SDK
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../../ivp/ivp_intern ../../ivp/ivp_collision ../../ivp/ivp_physics ../../ivp/ivp_surface_manager
      ../../ivp/ivp_utility ../../ivp/ivp_controller ../../ivp/ivp_compact_builder ../../ivp/havana/havok
      ../../ivp/havana
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../ivp/havana/havok/hk_physics/constraint/ball_socket/ball_socket_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/breakable_constraint/breakable_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/fixed/fixed_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/hinge/hinge_bp_builder.cpp
      ../../ivp/havana/havok/hk_physics/constraint/hinge/hinge_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/limited_ball_socket/limited_ball_socket_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/local_constraint_system/local_constraint_system.cpp
      ../../ivp/havana/havok/hk_physics/constraint/prismatic/prismatic_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/pulley/pulley_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/ragdoll/ragdoll_constraint.cpp
      ../../ivp/havana/havok/hk_physics/constraint/ragdoll/ragdoll_constraint_bp_builder.cpp
      ../../ivp/havana/havok/hk_physics/constraint/stiff_spring/stiff_spring_constraint.cpp
      ../../ivp/havana/havok/hk_physics/core/rigid_body_core.cpp
      ../../ivp/havana/havok/hk_physics/effector/rigid_body_binary_effector.cpp)

# hk_base_srv (hk_base_linux32_srv.mak)
bms_project(hk_base_srv stlib server ivp/havana/havok/hk_base lib/hk_base_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPHYSICS_EXPORTS HAVANA_CONSTRAINTS HAVOK_MOPP VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=_srv.so
    INCLUDES
      ../../../../common ../../../../public ../../../../public/tier0 ../../../../public/tier1
      ../../../../ivp/havana/havok ../../../../ivp/havana
    FLAGS
      -fvisibility=hidden
    SOURCES
      array/array.cpp
      base_types.cpp
      console.cpp
      hash/hash.cpp
      id_server/id_server.cpp
      memory/memory.cpp
      memory/memory_util.cpp
      stopwatch/stopwatch.cpp
      string/string.cpp)

# hk_math_srv (hk_math_linux32_srv.mak)
bms_project(hk_math_srv stlib server ivp/havana/havok/hk_math lib/hk_math_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPHYSICS_EXPORTS HAVANA_CONSTRAINTS HAVOK_MOPP VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=_srv.so
    INCLUDES
      ../../../../common ../../../../public ../../../../public/tier0 ../../../../public/tier1
      ../../../../ivp/havana/havok ../../../../ivp/havana ../../../../ivp/ivp_utility
    FLAGS
      -fvisibility=hidden
    SOURCES
      densematrix.cpp
      densematrix_util.cpp
      eulerangles.cpp
      gauss_elimination/gauss_elimination.cpp
      incr_lu/incr_lu.cpp
      lcp/lcp_solver.cpp
      math.cpp
      matrix3.cpp
      odesolve.cpp
      plane.cpp
      quaternion/quaternion.cpp
      quaternion/quaternion_util.cpp
      rotation.cpp
      spatial_matrix.cpp
      spatial_vector.cpp
      transform.cpp
      vector3/vector3.cpp
      vector3/vector3_util.cpp)

# ivp_compactbuilder_srv (ivp_compactbuilder_linux32_srv.mak)
bms_project(ivp_compactbuilder_srv stlib server ivp/ivp_compact_builder lib/ivp_compactbuilder_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      IVP_VERSION_SDK HAVOK_MOPP VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../../ivp/ivp_intern ../../ivp/ivp_collision ../../ivp/ivp_physics ../../ivp/ivp_surface_manager
      ../../ivp/ivp_utility ../../ivp/ivp_controller ../../ivp/ivp_compact_builder ../../ivp/havana/havok
      ../../ivp/havana
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../ivp/ivp_compact_builder/3dsimport_co.cxx
      ../../ivp/ivp_compact_builder/geompack_cutfac.cxx
      ../../ivp/ivp_compact_builder/geompack_cvdec3.cxx
      ../../ivp/ivp_compact_builder/geompack_drdec3.cxx
      ../../ivp/ivp_compact_builder/geompack_dsphdc.cxx
      ../../ivp/ivp_compact_builder/geompack_edght.cxx
      ../../ivp/ivp_compact_builder/geompack_initcb.cxx
      ../../ivp/ivp_compact_builder/geompack_insed3.cxx
      ../../ivp/ivp_compact_builder/geompack_insfac.cxx
      ../../ivp/ivp_compact_builder/geompack_insvr3.cxx
      ../../ivp/ivp_compact_builder/geompack_prime.cxx
      ../../ivp/ivp_compact_builder/geompack_ptpolg.cxx
      ../../ivp/ivp_compact_builder/geompack_resedg.cxx
      ../../ivp/ivp_compact_builder/ivp_compact_ledge_gen.cxx
      ../../ivp/ivp_compact_builder/ivp_compact_modify.cxx
      ../../ivp/ivp_compact_builder/ivp_compact_recursive.cxx
      ../../ivp/ivp_compact_builder/ivp_convex_decompositor.cxx
      ../../ivp/ivp_compact_builder/ivp_halfspacesoup.cxx
      ../../ivp/ivp_compact_builder/ivp_i_fpoint_vhash.cxx
      ../../ivp/ivp_compact_builder/ivp_i_point_vhash.cxx
      ../../ivp/ivp_compact_builder/ivp_object_polygon_tetra.cxx
      ../../ivp/ivp_compact_builder/ivp_rot_inertia_solver.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_halfspacesoup.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_ledge_soup.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_pointsoup.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_polygon_convex.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_polyhdrn_cncv.cxx
      ../../ivp/ivp_compact_builder/ivp_surbuild_q12.cxx
      ../../ivp/ivp_compact_builder/ivp_templates_intern.cxx
      ../../ivp/ivp_compact_builder/ivp_tetra_intrude.cxx
      ../../ivp/ivp_compact_builder/ivv_cluster_min_hash.cxx
      ../../ivp/ivp_compact_builder/qhull.cxx
      ../../ivp/ivp_compact_builder/qhull_geom.cxx
      ../../ivp/ivp_compact_builder/qhull_geom2.cxx
      ../../ivp/ivp_compact_builder/qhull_global.cxx
      ../../ivp/ivp_compact_builder/qhull_io.cxx
      ../../ivp/ivp_compact_builder/qhull_mem.cxx
      ../../ivp/ivp_compact_builder/qhull_merge.cxx
      ../../ivp/ivp_compact_builder/qhull_poly.cxx
      ../../ivp/ivp_compact_builder/qhull_poly2.cxx
      ../../ivp/ivp_compact_builder/qhull_qset.cxx
      ../../ivp/ivp_compact_builder/qhull_stat.cxx
      ../../ivp/ivp_compact_builder/qhull_user.cxx)

# ivp_physics_srv (ivp_physics_linux32_srv.mak)
bms_project(ivp_physics_srv stlib server ivp/ivp_physics lib/ivp_physics_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPHYSICS_EXPORTS IVP_VERSION_SDK HAVANA_CONSTRAINTS HAVOK_MOPP
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../../ivp/ivp_intern ../../ivp/ivp_collision ../../ivp/ivp_physics ../../ivp/ivp_surface_manager
      ../../ivp/ivp_utility ../../ivp/ivp_controller ../../ivp/ivp_compact_builder ../../ivp/havana/havok
      ../../ivp/havana
    FLAGS
      -fvisibility=hidden
    CXXFLAGS
      "SHELL:-include alloca.h"
    SOURCES
      ../../ivp/ivp_collision/ivp_3d_solver.cxx
      ../../ivp/ivp_collision/ivp_clustering_longrange.cxx
      ../../ivp/ivp_collision/ivp_clustering_lrange_hash.cxx
      ../../ivp/ivp_collision/ivp_clustering_visualizer.cxx
      ../../ivp/ivp_collision/ivp_clustering_visual_hash.cxx
      ../../ivp/ivp_collision/ivp_collision_filter.cxx
      ../../ivp/ivp_collision/ivp_coll_del_root_mindist.cxx
      ../../ivp/ivp_collision/ivp_compact_ledge.cxx
      ../../ivp/ivp_collision/ivp_compact_ledge_solver.cxx
      ../../ivp/ivp_collision/ivp_i_collision_vhash.cxx
      ../../ivp/ivp_collision/ivp_mindist.cxx
      ../../ivp/ivp_collision/ivp_mindist_debug.cxx
      ../../ivp/ivp_collision/ivp_mindist_event.cxx
      ../../ivp/ivp_collision/ivp_mindist_mcases.cxx
      ../../ivp/ivp_collision/ivp_mindist_minimize.cxx
      ../../ivp/ivp_collision/ivp_mindist_recursive.cxx
      ../../ivp/ivp_collision/ivp_oo_watcher.cxx
      ../../ivp/ivp_collision/ivp_range_manager.cxx
      ../../ivp/ivp_collision/ivp_ray_solver.cxx
      ../../ivp/ivp_controller/ivp_actuator.cxx
      ../../ivp/ivp_controller/ivp_actuator_spring.cxx
      ../../ivp/ivp_controller/ivp_buoyancy_solver.cxx
      ../../ivp/ivp_controller/ivp_car_system.cxx
      ../../ivp/ivp_controller/ivp_constraint.cxx
      ../../ivp/ivp_controller/ivp_constraint_car.cxx
      ../../ivp/ivp_controller/ivp_constraint_fixed_keyed.cxx
      ../../ivp/ivp_controller/ivp_constraint_local.cxx
      ../../ivp/ivp_controller/ivp_controller_airboat.cpp
      ../../ivp/ivp_controller/ivp_controller_buoyancy.cxx
      ../../ivp/ivp_controller/ivp_controller_floating.cxx
      ../../ivp/ivp_controller/ivp_controller_motion.cxx
      ../../ivp/ivp_controller/ivp_controller_raycast_car.cxx
      ../../ivp/ivp_controller/ivp_controller_stiff_spring.cxx
      ../../ivp/ivp_controller/ivp_controller_world_frict.cxx
      ../../ivp/ivp_controller/ivp_forcefield.cxx
      ../../ivp/ivp_controller/ivp_multidimensional_interp.cxx
      ../../ivp/ivp_controller/ivp_template_constraint.cxx
      ../../ivp/ivp_intern/ivp_ball.cxx
      ../../ivp/ivp_intern/ivp_calc_next_psi_solver.cxx
      ../../ivp/ivp_intern/ivp_controller_phantom.cxx
      ../../ivp/ivp_intern/ivp_core.cxx
      ../../ivp/ivp_intern/ivp_environment.cxx
      ../../ivp/ivp_intern/ivp_friction.cxx
      ../../ivp/ivp_intern/ivp_friction_gaps.cxx
      ../../ivp/ivp_intern/ivp_great_matrix.cxx
      ../../ivp/ivp_intern/ivp_hull_manager.cxx
      ../../ivp/ivp_intern/ivp_impact.cxx
      ../../ivp/ivp_intern/ivp_i_friction_hash.cxx
      ../../ivp/ivp_intern/ivp_i_object_vhash.cxx
      ../../ivp/ivp_intern/ivp_merge_core.cxx
      ../../ivp/ivp_intern/ivp_mindist_friction.cxx
      ../../ivp/ivp_intern/ivp_object.cxx
      ../../ivp/ivp_intern/ivp_object_attach.cxx
      ../../ivp/ivp_intern/ivp_physic.cxx
      ../../ivp/ivp_intern/ivp_physic_private.cxx
      ../../ivp/ivp_intern/ivp_polygon.cxx
      ../../ivp/ivp_intern/ivp_sim_unit.cxx
      ../../ivp/ivp_intern/ivp_solver_core_reaction.cxx
      ../../ivp/ivp_intern/ivp_time.cxx
      ../../ivp/ivp_physics/ivp_anomaly_manager.cxx
      ../../ivp/ivp_physics/ivp_betterdebugmanager.cxx
      ../../ivp/ivp_physics/ivp_betterstatisticsmanager.cxx
      ../../ivp/ivp_physics/ivp_cache_object.cxx
      ../../ivp/ivp_physics/ivp_liquid_surface_descript.cxx
      ../../ivp/ivp_physics/ivp_material.cxx
      ../../ivp/ivp_physics/ivp_performancecounter.cxx
      ../../ivp/ivp_physics/ivp_stat_manager_cback_con.cxx
      ../../ivp/ivp_physics/ivp_surface_manager.cxx
      ../../ivp/ivp_physics/ivp_templates.cxx
      ../../ivp/ivp_surface_manager/ivp_compact_surface.cxx
      ../../ivp/ivp_surface_manager/ivp_gridbuild_array.cxx
      ../../ivp/ivp_surface_manager/ivp_surman_grid.cxx
      ../../ivp/ivp_surface_manager/ivp_surman_polygon.cxx
      ../../ivp/ivp_utility/ivu_active_value.cxx
      ../../ivp/ivp_utility/ivu_bigvector.cxx
      ../../ivp/ivp_utility/ivu_geometry.cxx
      ../../ivp/ivp_utility/ivu_hash.cxx
      ../../ivp/ivp_utility/ivu_linear.cxx
      ../../ivp/ivp_utility/ivu_memory.cxx
      ../../ivp/ivp_utility/ivu_min_hash.cxx
      ../../ivp/ivp_utility/ivu_min_list.cxx
      ../../ivp/ivp_utility/ivu_os_dep.cxx
      ../../ivp/ivp_utility/ivu_quat.cxx
      ../../ivp/ivp_utility/ivu_string.cxx
      ../../ivp/ivp_utility/ivu_types.cxx
      ../../ivp/ivp_utility/ivu_vector.cxx
      ../../ivp/ivp_utility/ivu_vhash.cxx)

# lzma (lzma_linux32.mak)
bms_project(lzma stlib game utils/lzma lib/lzma
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      _NO_EXCEPTIONS _LZMA_PROB32 _7ZIP_ST VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      C ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      C/LzFind.c
      C/LzmaDec.c
      C/LzmaEnc.c
      lzma.cpp)

# lzma_srv (lzma_linux32_srv.mak)
bms_project(lzma_srv stlib server utils/lzma lib/lzma_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      _NO_EXCEPTIONS _LZMA_PROB32 _7ZIP_ST VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=_srv.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      C
    FLAGS
      -fvisibility=hidden
    SOURCES
      C/LzFind.c
      C/LzmaDec.c
      C/LzmaEnc.c
      lzma.cpp)

# vgui_surfacelib (vgui_surfacelib_linux32.mak)
bms_project(vgui_surfacelib stlib game vgui2/vgui_surfacelib lib/vgui_surfacelib
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ${BMS_FREETYPE_INCLUDES} ../../common ../../public ../../public/tier0
      ../../public/tier1 ${BMS_SDL_INCLUDES}
    PACKAGES
      FREETYPE FONTCONFIG
    FLAGS
      -fvisibility=hidden
    SOURCES
      BitmapFont.cpp
      FontAmalgam.cpp
      FontEffects.cpp
      FontManager.cpp
      linuxfont.cpp)

# choreoobjects (choreoobjects_linux32.mak)
bms_project(choreoobjects stlib game choreoobjects lib/choreoobjects
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../game/shared ../utils/common ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../game/shared/choreoactor.cpp
      ../game/shared/choreochannel.cpp
      ../game/shared/choreoevent.cpp
      ../game/shared/choreoscene.cpp
      ../game/shared/sceneimage.cpp)

# particles (particles_linux32.mak)
bms_project(particles stlib game particles lib/particles
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    FLAGS
      -fvisibility=hidden
    SOURCES
      addbuiltin_ops.cpp
      builtin_constraints.cpp
      builtin_initializers.cpp
      builtin_particle_emitters.cpp
      builtin_particle_forces.cpp
      builtin_particle_ops.cpp
      builtin_particle_render_ops.cpp
      particles.cpp
      particle_sort.cpp
      psheet.cpp)

# choreoobjects_srv (choreoobjects_linux32_srv.mak)
bms_project(choreoobjects_srv stlib server choreoobjects lib/choreoobjects_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../game/shared ../utils/common
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../game/shared/choreoactor.cpp
      ../game/shared/choreochannel.cpp
      ../game/shared/choreoevent.cpp
      ../game/shared/choreoscene.cpp
      ../game/shared/sceneimage.cpp)

# particles_srv (particles_linux32_srv.mak)
bms_project(particles_srv stlib server particles lib/particles_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    FLAGS
      -fvisibility=hidden
    SOURCES
      addbuiltin_ops.cpp
      builtin_constraints.cpp
      builtin_initializers.cpp
      builtin_particle_emitters.cpp
      builtin_particle_forces.cpp
      builtin_particle_ops.cpp
      builtin_particle_render_ops.cpp
      particles.cpp
      particle_sort.cpp
      psheet.cpp)

# libtier0 (tier0_linux32.mak)
bms_project(libtier0 shlib game tier0 game/bin/libtier0
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=tier0 BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED TIER0_DLL_EXPORT VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    FRAMEWORKS
      CoreServices
    LINKS
      interfaces
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/tier0/memoverride.cpp
      ../tier1/pathmatch.cpp
      assert_dialog.cpp
      commandline.cpp
      cpu.cpp
      cpumonitoring.cpp
      cpu_posix.cpp
      cpu_usage.cpp
      dbg.cpp
      dynfunction.cpp
      fasttimer.cpp
      mem.cpp
      memdbg.cpp
      memstd.cpp
      memvalidate.cpp
      mem_helpers.cpp
      minidump.cpp
      pch_tier0.cpp
      platform_posix.cpp
      PMELib.cpp
      pme_posix.cpp
      progressbar.cpp
      security.cpp
      stacktools.cpp
      systeminformation.cpp
      thread.cpp
      threadtools.cpp
      tier0_strtools.cpp
      tslist.cpp
      vcrmode_posix.cpp
      vprof.cpp)

# libtier0_srv (tier0_linux32_srv.mak)
bms_project(libtier0_srv shlib server tier0 game/bin/libtier0_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=tier0
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED TIER0_DLL_EXPORT VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    FRAMEWORKS
      CoreServices
    LINKS
      interfaces_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/tier0/memoverride.cpp
      ../tier1/pathmatch.cpp
      assert_dialog.cpp
      commandline.cpp
      cpu.cpp
      cpumonitoring.cpp
      cpu_posix.cpp
      cpu_usage.cpp
      dbg.cpp
      dynfunction.cpp
      fasttimer.cpp
      mem.cpp
      memdbg.cpp
      memstd.cpp
      memvalidate.cpp
      mem_helpers.cpp
      minidump.cpp
      pch_tier0.cpp
      platform_posix.cpp
      PMELib.cpp
      pme_posix.cpp
      progressbar.cpp
      security.cpp
      stacktools.cpp
      systeminformation.cpp
      thread.cpp
      threadtools.cpp
      tier0_strtools.cpp
      tslist.cpp
      vcrmode_posix.cpp
      vprof.cpp)

# libvstdlib (vstdlib_linux32.mak)
bms_project(libvstdlib shlib game vstdlib game/bin/libvstdlib
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=vstdlib BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED VSTDLIB_DLL_EXPORT VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    FRAMEWORKS
      CoreServices
    LINKS
      tier1 interfaces libtier0
    FLAGS
      -fvisibility=hidden -U_FORTIFY_SOURCE
    SOURCES
      ../public/tier0/memoverride.cpp
      coroutine.cpp
      cvar.cpp
      jobthread.cpp
      KeyValuesSystem.cpp
      osversion.cpp
      random.cpp
      vcover.cpp)

# libvstdlib_srv (vstdlib_linux32_srv.mak)
bms_project(libvstdlib_srv shlib server vstdlib game/bin/libvstdlib_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=vstdlib
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED VSTDLIB_DLL_EXPORT VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    PACKAGES
      ICONV
    FRAMEWORKS
      CoreServices
    LINKS
      tier1_srv interfaces_srv libtier0_srv
    FLAGS
      -fvisibility=hidden -U_FORTIFY_SOURCE
    SOURCES
      ../public/tier0/memoverride.cpp
      coroutine.cpp
      cvar.cpp
      jobthread.cpp
      KeyValuesSystem.cpp
      osversion.cpp
      random.cpp
      vcover.cpp)

# libtogl (togl_linux32.mak)
bms_project(libtogl shlib game togl game/bin/libtogl
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=togl BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED TOGL_DLL_EXPORT _snprintf=use_Q_snprintf_instead VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../ ../thirdparty/SDL2
    PACKAGES
      SDL ICONV
    FRAMEWORKS
      AppKit Carbon OpenGL
    LINKS
      tier1 interfaces tier2 mathlib libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    ADDITIONS
      linuxwin/glmgrcocoa.mm
    SOURCES
      ../public/tier0/memoverride.cpp
      ../togl/linuxwin/cglmbuffer.cpp
      ../togl/linuxwin/cglmfbo.cpp
      ../togl/linuxwin/cglmprogram.cpp
      ../togl/linuxwin/cglmquery.cpp
      ../togl/linuxwin/cglmtex.cpp
      ../togl/linuxwin/dx9asmtogl2.cpp
      ../togl/linuxwin/dxabstract.cpp
      ../togl/linuxwin/glentrypoints.cpp
      ../togl/linuxwin/glmgr.cpp
      ../togl/linuxwin/glmgrbasics.cpp)

# filesystem_stdio (filesystem_stdio_linux32.mak)
bms_project(filesystem_stdio shlib game filesystem game/bin/filesystem_stdio
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=filesystem_stdio BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED FILESYSTEM_STDIO_EXPORTS DONT_PROTECT_FILEIO_FUNCTIONS _USE_32BIT_TIME_T
      SUPPORT_PACKED_STORE VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    PACKAGES
      OPENSSL ICONV
    LINKS
      tier1 interfaces vpklib tier2 libtier0 libvstdlib
      darwin_cryptopp
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/crypto.cpp
      ../public/kevvaluescompiler.cpp
      ../public/tier0/memoverride.cpp
      ../public/zip_utils.cpp
      basefilesystem.cpp
      filesystem_async.cpp
      filesystem_stdio.cpp
      filetracker.cpp
      linux_support.cpp
      packfile.cpp
      QueuedLoader.cpp)

# engine (engine_linux32.mak)
bms_project(engine shlib game engine game/bin/engine
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=engine BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED REPLAY_ENABLED USE_CONVARS VOICE_OVER_IP
      BUMPMAP __USEA3D _ADD_EAX_ ENGINE_DLL
      VERSION_SAFE_STEAM_API_INTERFACES USE_BREAKPAD_HANDLER USE_WEBM_FOR_REPLAY VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so BMS_DARWIN_DESKTOP
    INCLUDES
      ${BMS_CURL_INCLUDES} ../common ../public ../public/tier0
      ../public/tier1 ./ audio audio/private
      audio/public ../vgui2/include ../vgui2/controls
    PACKAGES
      ZLIB OPENSSL STEAM SDL CURL ICONV
    FRAMEWORKS
      Carbon AppKit OpenAL CoreAudio AudioToolbox AudioUnit SystemConfiguration CoreFoundation
      IOKit CoreVideo
    LINKS
      tier1 interfaces replay_common appframework bitmap bzip2
      libjpeg dmxloader mathlib matsys_controls tier2 tier3
      vtf vgui_controls libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    ADDITIONS
      audio/private/snd_dev_openal.cpp
      audio/private/snd_dev_mac_audioqueue.cpp
      mac_game_ui.mm
    SOURCES
      ../common/language.cpp
      ../common/netmessages.cpp
      ../common/randoverride.cpp
      ../common/SourceAppInfo.cpp
      ../common/steamid.cpp
      ../common/vgui/vgui_basebudgetpanel.cpp
      ../common/vgui/vgui_budgetbargraphpanel.cpp
      ../common/vgui/vgui_budgethistorypanel.cpp
      ../common/vgui/vgui_budgetpanelshared.cpp
      ../public/blockingudpsocket.cpp
      ../public/bsptreedata.cpp
      ../public/builddisp.cpp
      ../public/collisionutils.cpp
      ../public/crtmemdebug.cpp
      ../public/dispcoll_common.cpp
      ../public/disp_common.cpp
      ../public/disp_powerinfo.cpp
      ../public/dt_recv.cpp
      ../public/dt_send.cpp
      ../public/dt_utlvector_common.cpp
      ../public/dt_utlvector_recv.cpp
      ../public/dt_utlvector_send.cpp
      ../public/editor_sendcommand.cpp
      ../public/filesystem_helpers.cpp
      ../public/filesystem_init.cpp
      ../public/lumpfiles.cpp
      ../public/networkvar.cpp
      ../public/registry.cpp
      ../public/scratchpad3d.cpp
      ../public/sentence.cpp
      ../public/studio.cpp
      ../public/tier0/memoverride.cpp
      ../public/vallocator.cpp
      ../public/vgui_controls/vgui_controls.cpp
      ../public/XUnzip.cpp
      ../public/XZip.cpp
      audio/audio_pch.cpp
      audio/private/circularbuffer.cpp
      audio/private/MPAFile.cpp
      audio/private/MPAHeader.cpp
      audio/private/snd_dev_common.cpp
      audio/private/snd_dev_sdl.cpp
      audio/private/snd_dma.cpp
      audio/private/snd_dsp.cpp
      audio/private/snd_mix.cpp
      audio/private/snd_mp3_source.cpp
      audio/private/snd_posix.cpp
      audio/private/snd_sentence_mixer.cpp
      audio/private/snd_wave_data.cpp
      audio/private/snd_wave_mixer.cpp
      audio/private/snd_wave_mixer_adpcm.cpp
      audio/private/snd_wave_mixer_mp3.cpp
      audio/private/snd_wave_source.cpp
      audio/private/snd_wave_temp.cpp
      audio/private/snd_win.cpp
      audio/private/VBRHeader.cpp
      audio/private/voice.cpp
      audio/private/voice_gain.cpp
      audio/private/voice_mixer_controls_openal.cpp
      audio/private/voice_record_openal.cpp
      audio/private/voice_sound_engine_interface.cpp
      audio/private/voice_wavefile.cpp
      audio/private/vox.cpp
      baseautocompletefilelist.cpp
      baseclient.cpp
      baseclientstate.cpp
      baseserver.cpp
      bitbuf_errorhandler.cpp
      bugreporter.cpp
      buildcubemaps.cpp
      cbenchmark.cpp
      CBlackMesaWorkshopBase.cpp
      CBlackMesaWorkshopClient.cpp
      ccs.cpp
      cdll_engine_int.cpp
      changeframelist.cpp
      cheatcodes.cpp
      checksum_engine.cpp
      client.cpp
      clientframe.cpp
      client_pch.cpp
      clockdriftmgr.cpp
      cl_bounded_cvars.cpp
      cl_check_process.cpp
      cl_demo.cpp
      cl_demoaction.cpp
      cl_demoactioneditors.cpp
      cl_demoactionmanager.cpp
      cl_demoaction_types.cpp
      cl_demoeditorpanel.cpp
      cl_demosmootherpanel.cpp
      cl_demouipanel.cpp
      cl_entityreport.cpp
      cl_ents_parse.cpp
      cl_foguipanel.cpp
      cl_localnetworkbackdoor.cpp
      cl_main.cpp
      cl_parse_event.cpp
      cl_pluginhelpers.cpp
      cl_pred.cpp
      cl_rcon.cpp
      cl_sessionmanager.cpp
      cl_steamauth.cpp
      cl_texturelistpanel.cpp
      cl_txviewpanel.cpp
      cmd.cpp
      cmodel.cpp
      cmodel_bsp.cpp
      cmodel_disp.cpp
      colorcorrectionpanel.cpp
      common.cpp
      console.cpp
      cvar.cpp
      debugoverlay.cpp
      debug_leafvis.cpp
      decals.cpp
      decal_clip.cpp
      demofile.cpp
      DevShotGenerator.cpp
      disp.cpp
      disp_defs.cpp
      disp_helpers.cpp
      disp_interface.cpp
      disp_mapload.cpp
      download.cpp
      DownloadListGenerator.cpp
      downloadthread.cpp
      dt.cpp
      dt_common_eng.cpp
      dt_encode.cpp
      dt_instrumentation.cpp
      dt_instrumentation_server.cpp
      dt_localtransfer.cpp
      dt_recv_decoder.cpp
      dt_recv_eng.cpp
      dt_send_eng.cpp
      dt_stack.cpp
      dt_test.cpp
      EngineMixerClient.cpp
      enginesingleuserfilter.cpp
      EngineSoundClient.cpp
      EngineSoundServer.cpp
      enginestats.cpp
      enginethreads.cpp
      enginetool.cpp
      enginetrace.cpp
      engine_replay_int.cpp
      engsoundservice.cpp
      filesystem_engine.cpp
      filetransfermgr.cpp
      GameEventManager.cpp
      GameEventManagerOld.cpp
      gametrace_engine.cpp
      gametype.cpp
      gl_draw.cpp
      gl_drawlights.cpp
      gl_lightmap.cpp
      gl_matsysiface.cpp
      gl_rlight.cpp
      gl_rmain.cpp
      gl_rmisc.cpp
      gl_rsurf.cpp
      gl_screen.cpp
      gl_shader.cpp
      gl_warp.cpp
      hltvclient.cpp
      hltvclientstate.cpp
      hltvdemo.cpp
      hltvserver.cpp
      hltvtest.cpp
      host.cpp
      host_cmd.cpp
      host_listmaps.cpp
      host_phonehome.cpp
      host_saverestore.cpp
      host_state.cpp
      initmathlib.cpp
      keys.cpp
      lightcache.cpp
      LoadScreenUpdate.cpp
      LocalNetworkBackdoor.cpp
      l_studio.cpp
      MapReslistGenerator.cpp
      matchmakingclient.cpp
      matchmakinghost.cpp
      matchmakingmigrate.cpp
      matchmakingqos.cpp
      matchmakingshared.cpp
      materialproxyfactory.cpp
      matsys_interface.cpp
      mem_fgets.cpp
      ModelInfo.cpp
      modelloader.cpp
      mod_vis.cpp
      networkstringtable.cpp
      networkstringtableclient.cpp
      NetworkStringTableItem.cpp
      networkstringtableserver.cpp
      net_chan.cpp
      net_synctags.cpp
      net_ws.cpp
      net_ws_queued_packet_sender.cpp
      OcclusionSystem.cpp
      Overlay.cpp
      packed_entity.cpp
      perfuipanel.cpp
      precache.cpp
      pr_edict.cpp
      pure_server.cpp
      quakedef.cpp
      randomstream.cpp
      render_pch.cpp
      replaydemo.cpp
      replaydemoplayer.cpp
      replayserver.cpp
      replay_internal.cpp
      rpt_engine.cpp
      r_areaportal.cpp
      r_decal.cpp
      r_efx.cpp
      r_linefile.cpp
      saverestore_filesystem.cpp
      servermsghandler.cpp
      server_pch.cpp
      Session.cpp
      shadowmgr.cpp
      snd_io.cpp
      socketcreator.cpp
      sound_shared.cpp
      spatialpartition.cpp
      startupscreen.cpp
      staticpropmgr.cpp
      sv_client.cpp
      sv_ents_write.cpp
      sv_filter.cpp
      sv_framesnapshot.cpp
      sv_ipratelimit.cpp
      sv_log.cpp
      sv_main.cpp
      sv_packedentities.cpp
      sv_plugin.cpp
      sv_precache.cpp
      sv_rcon.cpp
      sv_redirect.cpp
      sv_remoteaccess.cpp
      sv_steamauth.cpp
      sv_uploaddata.cpp
      sv_uploadgamestats.cpp
      sys_dll.cpp
      sys_dll2.cpp
      sys_engine.cpp
      sys_getmodes.cpp
      sys_linuxwind.cpp
      sys_mainwind.cpp
      testscriptmgr.cpp
      tmessage.cpp
      toolframework.cpp
      traceinit.cpp
      vengineserver_impl.cpp
      vgui_askconnectpanel.cpp
      vgui_basepanel.cpp
      vgui_baseui_interface.cpp
      vgui_budgetpanel.cpp
      vgui_DebugSystemPanel.cpp
      vgui_drawtreepanel.cpp
      vgui_helpers.cpp
      vgui_texturebudgetpanel.cpp
      vgui_vprofgraphpanel.cpp
      vgui_vprofpanel.cpp
      view.cpp
      voiceserver_impl.cpp
      vprof_engine.cpp
      vprof_record.cpp
      world.cpp
      xboxsystem.cpp
      zone.cpp)

# engine_srv (engine_linux32_srv.mak)
bms_project(engine_srv shlib server engine game/bin/engine_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=engine
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED REPLAY_ENABLED USE_CONVARS VOICE_OVER_IP
      BUMPMAP __USEA3D _ADD_EAX_ ENGINE_DLL
      VERSION_SAFE_STEAM_API_INTERFACES USE_BREAKPAD_HANDLER SWDS USE_WEBM_FOR_REPLAY
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ${BMS_CURL_INCLUDES} ../common ../public ../public/tier0
      ../public/tier1 ./ audio audio/private
      audio/public ../vgui2/include ../vgui2/controls
    PACKAGES
      ZLIB STEAM CURL ICONV
    FRAMEWORKS
      Carbon AppKit OpenAL CoreAudio AudioToolbox AudioUnit SystemConfiguration CoreFoundation
      IOKit CoreVideo
    LINKS
      tier1_srv interfaces_srv replay_common_srv appframework_srv bitmap_srv bzip2_srv
      dmxloader_srv mathlib_srv tier2_srv tier3_srv vtf_srv libtier0_srv
      libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/language.cpp
      ../common/netmessages.cpp
      ../common/randoverride.cpp
      ../common/SourceAppInfo.cpp
      ../common/steamid.cpp
      ../public/blockingudpsocket.cpp
      ../public/bsptreedata.cpp
      ../public/builddisp.cpp
      ../public/collisionutils.cpp
      ../public/crtmemdebug.cpp
      ../public/dispcoll_common.cpp
      ../public/disp_common.cpp
      ../public/disp_powerinfo.cpp
      ../public/dt_recv.cpp
      ../public/dt_send.cpp
      ../public/dt_utlvector_common.cpp
      ../public/dt_utlvector_recv.cpp
      ../public/dt_utlvector_send.cpp
      ../public/editor_sendcommand.cpp
      ../public/filesystem_helpers.cpp
      ../public/filesystem_init.cpp
      ../public/lumpfiles.cpp
      ../public/networkvar.cpp
      ../public/registry.cpp
      ../public/scratchpad3d.cpp
      ../public/sentence.cpp
      ../public/studio.cpp
      ../public/tier0/memoverride.cpp
      ../public/vallocator.cpp
      ../public/XUnzip.cpp
      ../public/XZip.cpp
      audio/private/snd_posix.cpp
      audio/private/voice_gain.cpp
      audio/private/voice_wavefile.cpp
      audio/private/vox.cpp
      baseautocompletefilelist.cpp
      baseclient.cpp
      baseclientstate.cpp
      baseserver.cpp
      bitbuf_errorhandler.cpp
      cbenchmark.cpp
      CBlackMesaWorkshopBase.cpp
      ccs.cpp
      changeframelist.cpp
      cheatcodes.cpp
      checksum_engine.cpp
      clientframe.cpp
      clockdriftmgr.cpp
      cl_check_process.cpp
      cl_null.cpp
      cmd.cpp
      cmodel.cpp
      cmodel_bsp.cpp
      cmodel_disp.cpp
      common.cpp
      console.cpp
      cvar.cpp
      decals.cpp
      decal_clip.cpp
      demofile.cpp
      DevShotGenerator.cpp
      disp.cpp
      disp_defs.cpp
      disp_helpers.cpp
      disp_interface.cpp
      disp_mapload.cpp
      DownloadListGenerator.cpp
      dt.cpp
      dt_common_eng.cpp
      dt_encode.cpp
      dt_instrumentation.cpp
      dt_instrumentation_server.cpp
      dt_localtransfer.cpp
      dt_recv_decoder.cpp
      dt_recv_eng.cpp
      dt_send_eng.cpp
      dt_stack.cpp
      dt_test.cpp
      enginesingleuserfilter.cpp
      EngineSoundServer.cpp
      enginestats.cpp
      enginethreads.cpp
      enginetrace.cpp
      engine_replay_int.cpp
      filesystem_engine.cpp
      filetransfermgr.cpp
      GameEventManager.cpp
      GameEventManagerOld.cpp
      gametrace_engine.cpp
      gametype.cpp
      gl_draw.cpp
      gl_rsurf.cpp
      gl_shader.cpp
      hltvclient.cpp
      hltvclientstate.cpp
      hltvdemo.cpp
      hltvserver.cpp
      hltvtest.cpp
      host.cpp
      host_cmd.cpp
      host_listmaps.cpp
      host_phonehome.cpp
      host_state.cpp
      initmathlib.cpp
      keys.cpp
      LocalNetworkBackdoor.cpp
      l_studio.cpp
      MapReslistGenerator.cpp
      materialproxyfactory.cpp
      matsys_interface.cpp
      mem_fgets.cpp
      ModelInfo.cpp
      modelloader.cpp
      mod_vis.cpp
      networkstringtable.cpp
      networkstringtableclient.cpp
      NetworkStringTableItem.cpp
      networkstringtableserver.cpp
      net_chan.cpp
      net_synctags.cpp
      net_ws.cpp
      net_ws_queued_packet_sender.cpp
      OcclusionSystem.cpp
      Overlay.cpp
      packed_entity.cpp
      precache.cpp
      pr_edict.cpp
      pure_server.cpp
      quakedef.cpp
      randomstream.cpp
      render_pch.cpp
      replaydemo.cpp
      replayserver.cpp
      replay_internal.cpp
      r_decal.cpp
      r_linefile.cpp
      servermsghandler.cpp
      server_pch.cpp
      snd_io.cpp
      socketcreator.cpp
      sound_shared.cpp
      spatialpartition.cpp
      staticpropmgr.cpp
      sv_client.cpp
      sv_ents_write.cpp
      sv_filter.cpp
      sv_framesnapshot.cpp
      sv_ipratelimit.cpp
      sv_log.cpp
      sv_main.cpp
      sv_packedentities.cpp
      sv_plugin.cpp
      sv_precache.cpp
      sv_rcon.cpp
      sv_redirect.cpp
      sv_remoteaccess.cpp
      sv_steamauth.cpp
      sv_uploaddata.cpp
      sv_uploadgamestats.cpp
      sys_dll.cpp
      sys_dll2.cpp
      sys_engine.cpp
      sys_linuxwind.cpp
      testscriptmgr.cpp
      tmessage.cpp
      toolframework.cpp
      traceinit.cpp
      vengineserver_impl.cpp
      voiceserver_impl.cpp
      vprof_engine.cpp
      vprof_record.cpp
      world.cpp
      zone.cpp)

# dedicated (dedicated_linux32.mak)
bms_project(dedicated shlib game dedicated game/bin/dedicated
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=dedicated BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED DEDICATED LAUNCHERONLY SUPPORT_PACKED_STORE
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ./ ../engine
    PACKAGES
      OPENSSL EDIT STEAM SDL ICONV
    FRAMEWORKS
      AppKit IOKit CoreVideo
    LINKS
      tier1 interfaces appframework mathlib tier2 tier3
      vpklib libtier0 libvstdlib darwin_cryptopp
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/netapi.cpp
      ../common/SteamAppStartup.cpp
      ../filesystem/basefilesystem.cpp
      ../filesystem/filesystem_async.cpp
      ../filesystem/filesystem_stdio.cpp
      ../filesystem/filetracker.cpp
      ../filesystem/linux_support.cpp
      ../filesystem/packfile.cpp
      ../filesystem/QueuedLoader.cpp
      ../public/filesystem_init.cpp
      ../public/tier0/memoverride.cpp
      ../public/zip_utils.cpp
      console/conproc.cpp
      console/textconsole.cpp
      console/TextConsoleUnix.cpp
      filesystem.cpp
      sys_common.cpp
      sys_ded.cpp
      sys_linux.cpp)

# dedicated_srv (dedicated_linux32_srv.mak)
bms_project(dedicated_srv shlib server dedicated game/bin/dedicated_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=dedicated
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED LAUNCHERONLY SUPPORT_PACKED_STORE VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ./ ../engine
    PACKAGES
      OPENSSL EDIT STEAM ICONV
    FRAMEWORKS
      AppKit IOKit CoreVideo
    LINKS
      tier1_srv interfaces_srv appframework_srv mathlib_srv tier2_srv tier3_srv
      vpklib_srv libtier0_srv libvstdlib_srv darwin_cryptopp
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/netapi.cpp
      ../common/SteamAppStartup.cpp
      ../filesystem/basefilesystem.cpp
      ../filesystem/filesystem_async.cpp
      ../filesystem/filesystem_stdio.cpp
      ../filesystem/filetracker.cpp
      ../filesystem/linux_support.cpp
      ../filesystem/packfile.cpp
      ../filesystem/QueuedLoader.cpp
      ../public/filesystem_init.cpp
      ../public/tier0/memoverride.cpp
      ../public/zip_utils.cpp
      console/conproc.cpp
      console/textconsole.cpp
      console/TextConsoleUnix.cpp
      filesystem.cpp
      sys_common.cpp
      sys_ded.cpp
      sys_linux.cpp)

# datacache (datacache_linux32.mak)
bms_project(datacache shlib game datacache game/bin/datacache
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=datacache BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED MDLCACHE_DLL_EXPORT VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces tier2 tier3 libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/studiobyteswap.cpp
      ../public/studio.cpp
      ../public/studio_virtualmodel.cpp
      ../public/tier0/memoverride.cpp
      datacache.cpp
      mdlcache.cpp
      precachesystem.cpp
      resourceaccesscontrol.cpp)

# datacache_srv (datacache_linux32_srv.mak)
bms_project(datacache_srv shlib server datacache game/bin/datacache_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=datacache
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED MDLCACHE_DLL_EXPORT VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    PACKAGES
      ICONV
    LINKS
      tier1_srv interfaces_srv tier2_srv tier3_srv libtier0_srv libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/studiobyteswap.cpp
      ../public/studio.cpp
      ../public/studio_virtualmodel.cpp
      ../public/tier0/memoverride.cpp
      datacache.cpp
      mdlcache.cpp
      precachesystem.cpp
      resourceaccesscontrol.cpp)

# materialsystem (materialsystem_linux32.mak)
bms_project(materialsystem shlib game materialsystem game/bin/materialsystem
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=materialsystem BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED DEFINE_MATERIALSYSTEM_INTERFACE MATERIALSYSTEM_EXPORTS _snprintf=use_Q_snprintf_instead
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces bitmap mathlib shaderlib tier2
      vtf libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/filesystem_helpers.cpp
      ../public/tier0/memoverride.cpp
      CColorCorrection.cpp
      cmaterial.cpp
      cmaterialdict.cpp
      CMaterialSubRect.cpp
      cmaterialsystem.cpp
      cmaterialvar.cpp
      cmaterial_queuefriendly.cpp
      cmatlightmaps.cpp
      cmatnullrendercontext.cpp
      cmatqueuedrendercontext.cpp
      cmatrendercontext.cpp
      colorspace.cpp
      ctexture.cpp
      ctexturecompositor.cpp
      imagepacker.cpp
      materialsystem_global.cpp
      mat_stub.cpp
      morph.cpp
      occlusionquerymgr.cpp
      pch_materialsystem.cpp
      shadersystem.cpp
      texturemanager.cpp)

# materialsystem_srv (materialsystem_linux32_srv.mak)
bms_project(materialsystem_srv shlib server materialsystem game/bin/materialsystem_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=materialsystem
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED DEFINE_MATERIALSYSTEM_INTERFACE MATERIALSYSTEM_EXPORTS _snprintf=use_Q_snprintf_instead
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    PACKAGES
      ICONV
    LINKS
      tier1_srv interfaces_srv bitmap_srv mathlib_srv shaderlib_srv tier2_srv
      vtf_srv libtier0_srv libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/filesystem_helpers.cpp
      ../public/tier0/memoverride.cpp
      CColorCorrection.cpp
      cmaterial.cpp
      cmaterialdict.cpp
      CMaterialSubRect.cpp
      cmaterialsystem.cpp
      cmaterialvar.cpp
      cmaterial_queuefriendly.cpp
      cmatlightmaps.cpp
      cmatnullrendercontext.cpp
      cmatqueuedrendercontext.cpp
      cmatrendercontext.cpp
      colorspace.cpp
      ctexture.cpp
      ctexturecompositor.cpp
      imagepacker.cpp
      materialsystem_global.cpp
      mat_stub.cpp
      morph.cpp
      occlusionquerymgr.cpp
      pch_materialsystem.cpp
      shadersystem.cpp
      texturemanager.cpp)

# shaderapiempty (shaderapiempty_linux32.mak)
bms_project(shaderapiempty shlib game materialsystem/shaderapiempty game/bin/shaderapiempty
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=shaderapiempty BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED SHADER_DLL_EXPORT VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../ ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/tier0/memoverride.cpp
      shaderapiempty.cpp)

# shaderapiempty_srv (shaderapiempty_linux32_srv.mak)
bms_project(shaderapiempty_srv shlib server materialsystem/shaderapiempty game/bin/shaderapiempty_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=shaderapiempty
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED SHADER_DLL_EXPORT VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../
    PACKAGES
      ICONV
    LINKS
      tier1_srv interfaces_srv libtier0_srv libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/tier0/memoverride.cpp
      shaderapiempty.cpp)

# studiorender (studiorender_linux32.mak)
bms_project(studiorender shlib game studiorender game/bin/studiorender
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=studiorender BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED STUDIORENDER_EXPORTS VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces bitmap mathlib tier2 tier3
      libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/tier0/memoverride.cpp
      flexrenderdata.cpp
      r_studio.cpp
      r_studiodecal.cpp
      r_studiodraw.cpp
      r_studiodraw_computeflexedvertex.cpp
      r_studioflex.cpp
      r_studiogettriangles.cpp
      r_studiolight.cpp
      r_studiostats.cpp
      studiorender.cpp
      studiorendercontext.cpp)

# studiorender_srv (studiorender_linux32_srv.mak)
bms_project(studiorender_srv shlib server studiorender game/bin/studiorender_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=studiorender
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED STUDIORENDER_EXPORTS VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    PACKAGES
      ICONV
    LINKS
      tier1_srv interfaces_srv bitmap_srv mathlib_srv tier2_srv tier3_srv
      libtier0_srv libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/tier0/memoverride.cpp
      flexrenderdata.cpp
      r_studio.cpp
      r_studiodecal.cpp
      r_studiodraw.cpp
      r_studiodraw_computeflexedvertex.cpp
      r_studioflex.cpp
      r_studiogettriangles.cpp
      r_studiolight.cpp
      r_studiostats.cpp
      studiorender.cpp
      studiorendercontext.cpp)

# vphysics (vphysics_linux32.mak)
bms_project(vphysics shlib game vphysics game/bin/vphysics
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=vphysics BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED VPHYSICS_EXPORTS HAVANA_CONSTRAINTS HAVOK_MOPP
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../ivp/ivp_intern ../ivp/ivp_collision ../ivp/ivp_physics ../ivp/ivp_surface_manager
      ../ivp/ivp_utility ../ivp/ivp_controller ../ivp/ivp_compact_builder ../ivp/havana/havok
      ../ivp/havana ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces havana_constraints hk_base hk_math ivp_compactbuilder
      ivp_physics mathlib tier2 libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/filesystem_helpers.cpp
      ../public/tier0/memoverride.cpp
      convert.cpp
      ledgewriter.cpp
      main.cpp
      physics_airboat.cpp
      physics_collide.cpp
      physics_constraint.cpp
      physics_controller_raycast_vehicle.cpp
      physics_environment.cpp
      physics_fluid.cpp
      physics_friction.cpp
      physics_material.cpp
      physics_motioncontroller.cpp
      physics_object.cpp
      physics_shadow.cpp
      physics_spring.cpp
      physics_vehicle.cpp
      physics_virtualmesh.cpp
      stdafx.cpp
      trace.cpp
      vcollide_parse.cpp
      vphysics_saverestore.cpp)

# vphysics_srv (vphysics_linux32_srv.mak)
bms_project(vphysics_srv shlib server vphysics game/bin/vphysics_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=vphysics
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED VPHYSICS_EXPORTS HAVANA_CONSTRAINTS HAVOK_MOPP
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../ivp/ivp_intern ../ivp/ivp_collision ../ivp/ivp_physics ../ivp/ivp_surface_manager
      ../ivp/ivp_utility ../ivp/ivp_controller ../ivp/ivp_compact_builder ../ivp/havana/havok
      ../ivp/havana
    PACKAGES
      ICONV
    LINKS
      tier1_srv interfaces_srv havana_constraints_srv hk_base_srv hk_math_srv ivp_compactbuilder_srv
      ivp_physics_srv mathlib_srv tier2_srv libtier0_srv libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/filesystem_helpers.cpp
      ../public/tier0/memoverride.cpp
      convert.cpp
      ledgewriter.cpp
      main.cpp
      physics_airboat.cpp
      physics_collide.cpp
      physics_constraint.cpp
      physics_controller_raycast_vehicle.cpp
      physics_environment.cpp
      physics_fluid.cpp
      physics_friction.cpp
      physics_material.cpp
      physics_motioncontroller.cpp
      physics_object.cpp
      physics_shadow.cpp
      physics_spring.cpp
      physics_vehicle.cpp
      physics_virtualmesh.cpp
      stdafx.cpp
      trace.cpp
      vcollide_parse.cpp
      vphysics_saverestore.cpp)

# soundemittersystem (soundemittersystem_linux32.mak)
bms_project(soundemittersystem shlib game soundemittersystem game/bin/soundemittersystem
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=soundemittersystem BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED SOUNDEMITTERSYSTEM_EXPORTS _WINDOWS VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ./ ../common ../public ../public/tier0
      ../public/tier1 ../game/shared ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../game/shared/interval.cpp
      ../public/SoundParametersInternal.cpp
      ../public/tier0/memoverride.cpp
      soundemittersystembase.cpp)

# soundemittersystem_srv (soundemittersystem_linux32_srv.mak)
bms_project(soundemittersystem_srv shlib server soundemittersystem game/bin/soundemittersystem_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=soundemittersystem
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED SOUNDEMITTERSYSTEM_EXPORTS _WINDOWS VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=_srv.so
    INCLUDES
      ./ ../common ../public ../public/tier0
      ../public/tier1 ../game/shared
    PACKAGES
      ICONV
    LINKS
      tier1_srv interfaces_srv libtier0_srv libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../game/shared/interval.cpp
      ../public/SoundParametersInternal.cpp
      ../public/tier0/memoverride.cpp
      soundemittersystembase.cpp)

# scenefilecache (scenefilecache_linux32.mak)
bms_project(scenefilecache shlib game scenefilecache game/bin/scenefilecache
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=scenefilecache BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED _WINDOWS VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ./ ../common ../public ../public/tier0
      ../public/tier1 ../game/shared ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/tier0/memoverride.cpp
      SceneFileCache.cpp)

# scenefilecache_srv (scenefilecache_linux32_srv.mak)
bms_project(scenefilecache_srv shlib server scenefilecache game/bin/scenefilecache_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=scenefilecache
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED _WINDOWS VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ./ ../common ../public ../public/tier0
      ../public/tier1 ../game/shared
    PACKAGES
      ICONV
    LINKS
      tier1_srv interfaces_srv libtier0_srv libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/tier0/memoverride.cpp
      SceneFileCache.cpp)

# replay (replay_linux32.mak)
bms_project(replay shlib game replay game/bin/replay
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=replay BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED REPLAY_DLL REPLAY_ENABLED VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ${BMS_CURL_INCLUDES} ../common ../public ../public/tier0
      ../public/tier1 ${BMS_SDL_INCLUDES}
    PACKAGES
      OPENSSL PNG ZLIB CURL ICONV
    LINKS
      tier1 interfaces tier2 mathlib bitmap replay_common
      lzma vtf bzip2 libjpeg libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/imageutils.cpp
      ../common/netmessages.cpp
      ../public/tier0/memoverride.cpp
      baserecordingsession.cpp
      baserecordingsessionblock.cpp
      baserecordingsessionblockmanager.cpp
      baserecordingsessionmanager.cpp
      basethinker.cpp
      cl_commands.cpp
      cl_cvars.cpp
      cl_downloader.cpp
      cl_performancecontroller.cpp
      cl_performancemanager.cpp
      cl_recordingsession.cpp
      cl_recordingsessionblock.cpp
      cl_recordingsessionblockmanager.cpp
      cl_recordingsessionmanager.cpp
      cl_renderqueue.cpp
      cl_replaycontext.cpp
      cl_replaymanager.cpp
      cl_replaymovie.cpp
      cl_replaymoviemanager.cpp
      cl_screenshotmanager.cpp
      cl_sessionblockdownloader.cpp
      cl_sessioninfodownloader.cpp
      compression.cpp
      errorsystem.cpp
      managertest.cpp
      replaysystem.cpp
      replay_dbg.cpp
      replay_reconstructor.cpp
      sessioninfoheader.cpp
      shared_cvars.cpp
      shared_replaycontext.cpp
      spew.cpp
      sv_basejob.cpp
      sv_commands.cpp
      sv_cvars.cpp
      sv_filepublish.cpp
      sv_fileservercleanup.cpp
      sv_ftp.cpp
      sv_publishtest.cpp
      sv_recordingsession.cpp
      sv_recordingsessionblock.cpp
      sv_recordingsessionblockmanager.cpp
      sv_recordingsessionmanager.cpp
      sv_replaycontext.cpp
      sv_sessionblockpublisher.cpp
      sv_sessioninfopublisher.cpp
      sv_sessionpublishmanager.cpp
      sv_sessionrecorder.cpp
      thinkmanager.cpp)

# replay_srv (replay_linux32_srv.mak)
bms_project(replay_srv shlib server replay game/bin/replay_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=replay
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED REPLAY_DLL REPLAY_ENABLED SWDS
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ${BMS_CURL_INCLUDES} ../common ../public ../public/tier0
      ../public/tier1
    PACKAGES
      OPENSSL PNG ZLIB CURL ICONV
    LINKS
      tier1_srv interfaces_srv tier2_srv mathlib_srv bitmap_srv replay_common_srv
      lzma_srv vtf_srv bzip2_srv libtier0_srv libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/netmessages.cpp
      ../public/tier0/memoverride.cpp
      baserecordingsession.cpp
      baserecordingsessionblock.cpp
      baserecordingsessionblockmanager.cpp
      baserecordingsessionmanager.cpp
      basethinker.cpp
      compression.cpp
      errorsystem.cpp
      replaysystem.cpp
      replay_dbg.cpp
      sessioninfoheader.cpp
      shared_cvars.cpp
      shared_replaycontext.cpp
      spew.cpp
      sv_basejob.cpp
      sv_commands.cpp
      sv_cvars.cpp
      sv_filepublish.cpp
      sv_fileservercleanup.cpp
      sv_ftp.cpp
      sv_publishtest.cpp
      sv_recordingsession.cpp
      sv_recordingsessionblock.cpp
      sv_recordingsessionblockmanager.cpp
      sv_recordingsessionmanager.cpp
      sv_replaycontext.cpp
      sv_sessionblockpublisher.cpp
      sv_sessioninfopublisher.cpp
      sv_sessionpublishmanager.cpp
      sv_sessionrecorder.cpp
      thinkmanager.cpp)

# inputsystem (inputsystem_linux32.mak)
bms_project(inputsystem shlib game inputsystem game/bin/inputsystem
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=inputsystem BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED VERSION_SAFE_STEAM_API_INTERFACES VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    PACKAGES
      SDL STEAM ICONV
    LINKS
      tier1 interfaces tier1 tier2 libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/tier0/memoverride.cpp
      inputsystem.cpp
      inputsystem_linux32.cpp
      key_translation.cpp
      steamcontroller.cpp)

# launcher (launcher_linux32.mak)
bms_project(launcher shlib game launcher game/bin/launcher
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=launcher BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED LAUNCHERONLY VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    PACKAGES
      STEAM SDL SDL_MIXER ICONV
    FRAMEWORKS
      AppKit CoreGraphics Carbon OpenGL IOKit CoreVideo
    LINKS
      tier1 interfaces appframework tier2 tier3 libtier0
      libvstdlib libtogl
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/filesystem_init.cpp
      ../public/tier0/memoverride.cpp
      launcher.cpp
      reslistgenerator.cpp)

# shaderapidx9 (shaderapidx9_linux32.mak)
bms_project(shaderapidx9 shlib game materialsystem/shaderapidx9 game/bin/shaderapidx9
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=shaderapidx9 BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED SHADERAPIDX9 SHADER_DLL_EXPORT _snprintf=use_Q_snprintf_instead
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../ ../../thirdparty/SDL2
    PACKAGES
      SDL ICONV
    FRAMEWORKS
      OpenGL
    LINKS
      tier1 interfaces bitmap mathlib tier2 bzip2
      libtier0 libvstdlib libtogl
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/filesystem_helpers.cpp
      ../../public/tier0/memoverride.cpp
      colorformatdx8.cpp
      cvballoctracker.cpp
      hardwareconfig.cpp
      meshbase.cpp
      meshdx8.cpp
      shaderapibase.cpp
      shaderapidx8.cpp
      shaderdevicebase.cpp
      shaderdevicedx8.cpp
      shadershadowdx8.cpp
      texturedx8.cpp
      TransitionTable.cpp
      vertexdecl.cpp
      vertexshaderdx8.cpp
      winutils.cpp)

# stdshader_dbg (stdshader_dbg_linux32.mak)
bms_project(stdshader_dbg shlib game materialsystem/stdshaders game/bin/stdshader_dbg
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=stdshader_dbg BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED STDSHADER_DBG_DLL_EXPORT FAST_MATERIALVAR_ACCESS VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      fxctmp9 vshtmp9 ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces mathlib shaderlib libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/tier0/memoverride.cpp
      BaseVSShader.cpp
      debugdepth.cpp
      DebugDrawEnvmapMask.cpp
      debugluxel.cpp
      debugnormalmap.cpp
      debugtangentspace.cpp
      fillrate.cpp)

# stdshader_dx9 (stdshader_dx9_linux32.mak)
bms_project(stdshader_dx9 shlib game materialsystem/stdshaders game/bin/stdshader_dx9
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=stdshader_dx9 BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED STDSHADER_DX9_DLL_EXPORT FAST_MATERIALVAR_ACCESS VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      fxctmp9 vshtmp9 ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces mathlib shaderlib libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/tier0/memoverride.cpp
      AccumBuff4Sample.cpp
      accumbuff5sample.cpp
      aftershock.cpp
      aftershock_helper.cpp
      BaseVSShader.cpp
      bik_dx90.cpp
      Bloom.cpp
      blurcombine.cpp
      blurcombine_final.cpp
      BlurFilterX.cpp
      BlurFilterY.cpp
      bms_color_mod_pass_helper.cpp
      bms_flare.cpp
      bms_flare_modulate.cpp
      bms_flare_threshold.cpp
      bms_lightmapped_4wayblend.cpp
      bms_postprocess.cpp
      bms_scanlines.cpp
      BufferClearObeyStencil_dx9.cpp
      cable_dx9.cpp
      cloak.cpp
      cloak_blended_pass_helper.cpp
      cloak_dx9_helper.cpp
      cloud_dx9.cpp
      colorcorrection.cpp
      color_projection.cpp
      compositor.cpp
      copyshader.cpp
      core_dx9.cpp
      csmshadowbuffer.cpp
      debugmrttexture.cpp
      DebugTextureView.cpp
      DecalBaseTimesLightmapAlphaBlendSelfIllum_dx9.cpp
      DecalModulate_dx9.cpp
      depthcopy.cpp
      depthwrite.cpp
      Downsample.cpp
      downsample_nohdr.cpp
      emissive_scroll_blended_pass_helper.cpp
      Engine_Post_dx9.cpp
      eyeglint_dx9.cpp
      eyes_dx8_dx9_helper.cpp
      eyes_dx9.cpp
      eye_refract.cpp
      eye_refract_helper.cpp
      filmdust_dx8_dx9.cpp
      filmgrain_dx8_dx9.cpp
      flesh_interior_blended_pass_helper.cpp
      floatcombine.cpp
      floatcombine_autoexpose.cpp
      floattoscreen.cpp
      floattoscreen_vanilla.cpp
      fpsindicator.cpp
      gb4way.cpp
      gbbrush.cpp
      gbeyes.cpp
      gbfast.cpp
      gblight.cpp
      gbprop.cpp
      gbprop_debug.cpp
      gbskin.cpp
      gbskin_debug.cpp
      gbxog.cpp
      grblur.cpp
      grdisk.cpp
      grfinal.cpp
      grmask.cpp
      grportal.cpp
      grportalmask.cpp
      HDRCombineTo16Bit.cpp
      HDRSelectRange.cpp
      hsl_filmgrain_pass1.cpp
      hsl_filmgrain_pass2.cpp
      hsv.cpp
      introscreenspaceeffect.cpp
      lightmappedgeneric_dx9.cpp
      lightmappedgeneric_dx9_helper.cpp
      lightmappedreflective.cpp
      lightmapped_4wayblend.cpp
      lightmapped_4wayblend_dx9_helper.cpp
      modulate_dx9.cpp
      MonitorScreen_dx9.cpp
      motion_blur_dx9.cpp
      nihishield.cpp
      nihi_vortex_shield.cpp
      occlusion_dx9.cpp
      particlelitgeneric_dx9.cpp
      particlelitgeneric_dx9_helper.cpp
      particlesphere_dx9.cpp
      portal.cpp
      portalstaticoverlay.cpp
      portal_refract.cpp
      portal_refract_helper.cpp
      pyro_vision.cpp
      refract.cpp
      refract_dx9_helper.cpp
      sample4x4.cpp
      sample4x4_blend.cpp
      screenspace_general.cpp
      sfm_blurfilterx.cpp
      sfm_blurfiltery.cpp
      sfm_downsample.cpp
      sfm_integercombine.cpp
      shadow.cpp
      shadowbuild_dx9.cpp
      shadowmodel_dx9.cpp
      shatteredglass.cpp
      showz.cpp
      skin_dx9_helper.cpp
      sky_dx9.cpp
      sky_hdr_dx9.cpp
      solidenergy_dx9.cpp
      solidenergy_dx9_helper.cpp
      spritecard.cpp
      sprite_dx9.cpp
      teeth.cpp
      TreeLeaf.cpp
      unlitgeneric_dx9.cpp
      unlittwotexture_dx9.cpp
      vertexlitgeneric_dx9.cpp
      vertexlitgeneric_dx9_helper.cpp
      volume_clouds.cpp
      volume_clouds_helper.cpp
      vortwarp_dx9.cpp
      vr_distort_hud.cpp
      vr_distort_texture.cpp
      warp.cpp
      water.cpp
      weapon_sheen_pass_helper.cpp
      windowimposter_dx90.cpp
      wireframe_dx9.cpp
      worldtwotextureblend.cpp
      worldvertexalpha.cpp
      worldvertextransition.cpp
      worldvertextransition_dx8_helper.cpp
      writestencil_dx9.cpp
      writez_dx9.cpp
      xbownewscope_gather.cpp)

# vgui2 (vgui_dll_linux32.mak)
bms_project(vgui2 shlib game vgui2/src game/bin/vgui2
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=vgui2 BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED DONT_PROTECT_FILEIO_FUNCTIONS VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ${BMS_FREETYPE_INCLUDES} ../../common ../../public ../../public/tier0
      ../../public/tier1 ../include ../../thirdparty
    PACKAGES
      SDL FREETYPE FONTCONFIG ICONV
    FRAMEWORKS
      AppKit CoreText
    LINKS
      tier1 interfaces vgui_surfacelib tier2 tier3 libtier0
      libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/filesystem_helpers.cpp
      ../../public/filesystem_init.cpp
      ../../public/tier0/memoverride.cpp
      ../../public/UnicodeFileHelpers.cpp
      Bitmap.cpp
      Border.cpp
      fileimage.cpp
      ImageBorder.cpp
      InputWin32.cpp
      keyrepeat.cpp
      LocalizedStringTable.cpp
      MemoryBitmap.cpp
      MessageListener.cpp
      ScalableImageBorder.cpp
      Scheme.cpp
      system_posix.cpp
      vgui.cpp
      vgui_internal.cpp
      vgui_key_translation.cpp
      VPanel.cpp
      VPanelWrapper.cpp)

# vguimatsurface (vguimatsurface_linux32.mak)
bms_project(vguimatsurface shlib game vguimatsurface game/bin/vguimatsurface
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=vguimatsurface BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED BENCHMARK VGUIMATSURFACE_DLL_EXPORT GAMEUI_EXPORTS
      DONT_PROTECT_FILEIO_FUNCTIONS VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ${BMS_FREETYPE_INCLUDES} ../common ../public ../public/tier0
      ../public/tier1
    PACKAGES
      SDL FREETYPE FONTCONFIG ICONV
    FRAMEWORKS
      AppKit CoreText
    LINKS
      tier1 interfaces bitmap mathlib tier2 tier3
      vgui_controls vgui_surfacelib libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/filesystem_helpers.cpp
      ../public/tier0/memoverride.cpp
      ../public/vgui_controls/vgui_controls.cpp
      ../vgui2/src/vgui_key_translation.cpp
      Clip2D.cpp
      Cursor.cpp
      FontTextureCache.cpp
      Input.cpp
      MatSystemSurface.cpp
      TextureDictionary.cpp)

# GameUI (GameUI_linux32.mak)
bms_project(GameUI shlib game gameui game/bin/GameUI
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=GameUI BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED GAMEUI_EXPORTS VERSION_SAFE_STEAM_API_INTERFACES VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ./ ../vgui2/include ../vgui2/controls ../common/GameUI
    PACKAGES
      PNG ZLIB STEAM SDL ICONV
    LINKS
      tier1 interfaces bitmap dmxloader mathlib matsys_controls
      tier2 tier3 vgui_controls vtf libjpeg libtier0
      libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/GameUI/cvarslider.cpp
      ../common/GameUI/ObjectList.cpp
      ../common/GameUI/scriptobject.cpp
      ../common/imageutils.cpp
      ../common/language.cpp
      ../public/bone_setup.cpp
      ../public/CharacterFile.cpp
      ../public/collisionutils.cpp
      ../public/studio.cpp
      ../public/tier0/memoverride.cpp
      ../public/vgui_controls/vgui_controls.cpp
      AddonDialog.cpp
      BackgroundMenuButton.cpp
      BasePanel.cpp
      BaseSaveGameDialog.cpp
      BenchmarkDialog.cpp
      BitmapImagePanel.cpp
      BlackMesa/BlackMesaBaseFrame.cpp
      BlackMesa/BlackMesaBasePanel.cpp
      BlackMesa/DropDownMenu.cpp
      BlackMesa/FlyoutMenu.cpp
      BlackMesa/GenericConfirmation.cpp
      BlackMesa/GenericPanelList.cpp
      BlackMesa/HybridButton.cpp
      BlackMesa/LoadSaveGame.cpp
      BlackMesa/MainMenu.cpp
      BlackMesa/NewGame.cpp
      BlackMesa/Options.cpp
      BonusMapsDatabase.cpp
      BonusMapsDialog.cpp
      CharacterDialog.cpp
      CharacterPreview.cpp
      CharacterSubFace.cpp
      CharacterSubItems.cpp
      CharacterSubModel.cpp
      CommandCheckButton.cpp
      CommentaryDialog.cpp
      CommentaryExplanationDialog.cpp
      ContentControlDialog.cpp
      ControllerDialog.cpp
      CreateMultiplayerGameBotPage.cpp
      CreateMultiplayerGameDialog.cpp
      CreateMultiplayerGameGameplayPage.cpp
      CreateMultiplayerGameServerPage.cpp
      CustomTabExplanationDialog.cpp
      CvarNegateCheckButton.cpp
      CvarTextEntry.cpp
      CvarToggleCheckButton.cpp
      GameConsole.cpp
      GameConsoleDialog.cpp
      GameUI_Interface.cpp
      gameui_util.cpp
      HapticControlBox.cpp
      KeyToggleCheckButton.cpp
      LabeledCommandComboBox.cpp
      LoadCommentaryDialog.cpp
      LoadGameDialog.cpp
      LoadGameDialog_Xbox.cpp
      LoadingDialog.cpp
      matchmaking/achievementsdialog.cpp
      matchmaking/basedialog.cpp
      matchmaking/dialogmenu.cpp
      matchmaking/leaderboarddialog.cpp
      matchmaking/matchmakingbasepanel.cpp
      matchmaking/pausedialog.cpp
      matchmaking/sessionbrowserdialog.cpp
      matchmaking/sessionlobbydialog.cpp
      matchmaking/sessionoptionsdialog.cpp
      matchmaking/welcomedialog.cpp
      ModInfo.cpp
      MouseMessageForwardingPanel.cpp
      MultiplayerAdvancedDialog.cpp
      NewGameDialog.cpp
      OptionsDialog.cpp
      OptionsDialog_Xbox.cpp
      OptionsSubAudio.cpp
      OptionsSubBlackMesa.cpp
      OptionsSubDifficulty.cpp
      OptionsSubGame.cpp
      OptionsSubKeyboard.cpp
      OptionsSubMouse.cpp
      OptionsSubMultiplayer.cpp
      OptionsSubPortal.cpp
      OptionsSubVideo.cpp
      OptionsSubVoice.cpp
      PanelListPanel.cpp
      PlayerListDialog.cpp
      RunGameEngine.cpp
      SaveGameBrowserDialog.cpp
      SaveGameDialog.cpp
      SaveGameDialog_Xbox.cpp
      Sys_Utils.cpp
      TextEntryBox.cpp
      TGAImagePanel.cpp
      URLButton.cpp
      vcontrolslistpanel.cpp
      VGuiSystemModuleLoader.cpp)

# ServerBrowser (ServerBrowser_linux32.mak)
bms_project(ServerBrowser shlib game serverbrowser game/bin/ServerBrowser
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=ServerBrowser BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED VERSION_SAFE_STEAM_API_INTERFACES SERVERBROWSER_EXPORTS GAME_SRC
      _USE_32BIT_TIME_T VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    PACKAGES
      STEAM ICONV
    LINKS
      tier1 interfaces tier2 tier3 vgui_controls mathlib
      libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/ServerBrowser/blacklisted_server_manager.cpp
      ../public/tier0/memoverride.cpp
      ../public/vgui_controls/vgui_controls.cpp
      BaseGamesPage.cpp
      BlacklistedServers.cpp
      CustomGames.cpp
      DialogAddServer.cpp
      DialogGameInfo.cpp
      DialogServerPassword.cpp
      FavoriteGames.cpp
      FriendsGames.cpp
      HistoryGames.cpp
      InternetGames.cpp
      LanGames.cpp
      ModList.cpp
      QuickListPanel.cpp
      ServerBrowser.cpp
      ServerBrowserDialog.cpp
      ServerContextMenu.cpp
      ServerListCompare.cpp
      SpectateGames.cpp
      VACBannedConnRefusedDialog.cpp)

# bsppack (bsppack_linux32.mak)
bms_project(bsppack shlib game utils/bsppack game/bin/bsppack
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=bsppack BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED BSPPACK_EXPORTS ZIP_SUPPORT_LZMA_ENCODE VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../common ../../common ../../public ../../public/tier0
      ../../public/tier1 ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces mathlib tier2 lzma libtier0
      libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../filesystem/linux_support.cpp
      ../../public/filesystem_helpers.cpp
      ../../public/filesystem_init.cpp
      ../../public/lumpfiles.cpp
      ../../public/tier0/memoverride.cpp
      ../../public/zip_utils.cpp
      ../common/bsplib.cpp
      ../common/cmdlib.cpp
      ../common/filesystem_tools.cpp
      ../common/scriplib.cpp
      bsppack.cpp)

# bugreporter_filequeue (bugreporter_filequeue_linux32.mak)
bms_project(bugreporter_filequeue shlib game utils/bugreporter_filequeue game/bin/bugreporter_filequeue
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=bugreporter_filequeue BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED BUGREPORTER_EXPORTS VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../common ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/tier0/memoverride.cpp
      bugreporter.cpp)

# bugreporter_public (bugreporter_public_linux32.mak)
bms_project(bugreporter_public shlib game utils/bugreporter_public game/bin/bugreporter_public
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=bugreporter_public BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED bugreporter_public_EXPORTS VPCGAMECAPS=VALVE SOURCE1=1
      VPCGAME=valve _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../common ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces mathlib libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/blockingudpsocket.cpp
      ../../public/tier0/memoverride.cpp
      bugreporter_public.cpp
      bugreporter_upload.cpp)

# serverplugin_empty (serverplugin_empty_linux32.mak)
bms_project(serverplugin_empty shlib game utils/serverplugin_sample game/bin/serverplugin_empty
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=serverplugin_empty BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED serverplugin_emptyONLY _MBCS VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../../game/server ../../game/shared ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces mathlib tier2 libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/tier0/memoverride.cpp
      serverplugin_bot.cpp
      serverplugin_empty.cpp)

# sourcevr (sourcevr_linux32.mak)
bms_project(sourcevr shlib game sourcevr game/bin/sourcevr
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=sourcevr BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED SOURCEVR_DLL VERSION_SAFE_STEAM_API_INTERFACES VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    PACKAGES
      STEAM ICONV
    FRAMEWORKS
      AppKit IOKit CoreVideo
    LINKS
      tier1 interfaces mathlib tier2 tier3 appframework
      libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    ADDITIONS
      openvr_darwin.cpp
    SOURCES
      ../public/tier0/memoverride.cpp
      ../sourcevr/sourcevirtualreality.cpp
      ../sourcevr/stdafx.cpp)

# vtex_dll (vtex_dll_linux32.mak)
bms_project(vtex_dll shlib game utils/vtex game/bin/vtex_dll
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=vtex_dll BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED VTEX_DLL VTEX_DLL_EXPORTS PROTECTED_THINGS_DISABLE
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../common ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    LINKS
      tier1 interfaces bitmap mathlib tier2 vtf
      libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../public/filesystem_helpers.cpp
      ../../public/filesystem_init.cpp
      ../../public/tier0/memoverride.cpp
      ../common/cmdlib.cpp
      ../common/filesystem_tools.cpp
      vtex.cpp)

# srcds_linux (dedicated_main_linux32_srv.mak)
bms_project(srcds_linux program server dedicated_main game/srcds_osx
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 _DLL_EXT=_srv.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../common/SteamAppStartup.cpp
      main.cpp)

# bms_linux (launcher_main_linux32.mak)
bms_project(bms_linux program game launcher_main game/bms_osx
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX BINK_VIDEO GL_GLEXT_PROTOTYPES
      DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD FRAME_POINTER_OMISSION_DISABLED
      fopen=dont_use_fopen VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
    FLAGS
      -fvisibility=hidden
    LINKFLAGS
      -Wl,-sectcreate,__TEXT,__info_plist,${CMAKE_SOURCE_DIR}/launcher_main/black_mesa_osx.plist
    SOURCES
      main.cpp)

# server (server_linux32_bms.mak)
bms_project(server shlib game game/server game/bms/bin/server
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=server BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED GAME_DLL VECTOR VERSION_SAFE_STEAM_API_INTERFACES
      _snprintf=use_Q_snprintf_instead SWDS RAD_TELEMETRY_DISABLED HL2_DLL
      USE_NAV_MESH NEXT_BOT GLOWS_ENABLE VPCGAMECAPS=BMS
      SOURCE1=1 VPCGAME=bms _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ./ ../../game/shared ../../utils/common ../../game/server/NextBot
      ../../game/shared/hl2 ./hl2 ./bms ../../game/shared/bms
      ${BMS_SDL_INCLUDES}
    PACKAGES
      STEAM ICONV
    LINKS
      tier1 interfaces choreoobjects dmxloader mathlib particles
      tier2 tier3 libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../common/language.cpp
      ../../common/randoverride.cpp
      ../../game/server/ai_activity.cpp
      ../../game/server/ai_baseactor.cpp
      ../../game/server/ai_basehumanoid.cpp
      ../../game/server/ai_basenpc.cpp
      ../../game/server/ai_basenpc_flyer.cpp
      ../../game/server/ai_basenpc_flyer_new.cpp
      ../../game/server/ai_basenpc_movement.cpp
      ../../game/server/ai_basenpc_physicsflyer.cpp
      ../../game/server/ai_basenpc_schedule.cpp
      ../../game/server/ai_basenpc_squad.cpp
      ../../game/server/ai_behavior.cpp
      ../../game/server/ai_behavior_follow.cpp
      ../../game/server/ai_behavior_lead.cpp
      ../../game/server/ai_behavior_standoff.cpp
      ../../game/server/ai_blended_movement.cpp
      ../../game/server/ai_concommands.cpp
      ../../game/server/ai_condition.cpp
      ../../game/server/AI_Criteria.cpp
      ../../game/server/ai_default.cpp
      ../../game/server/ai_dynamiclink.cpp
      ../../game/server/ai_event.cpp
      ../../game/server/ai_goalentity.cpp
      ../../game/server/ai_hint.cpp
      ../../game/server/ai_hull.cpp
      ../../game/server/ai_initutils.cpp
      ../../game/server/AI_Interest_Target.cpp
      ../../game/server/ai_link.cpp
      ../../game/server/ai_localnavigator.cpp
      ../../game/server/ai_looktarget.cpp
      ../../game/server/ai_memory.cpp
      ../../game/server/ai_motor.cpp
      ../../game/server/ai_moveprobe.cpp
      ../../game/server/ai_moveshoot.cpp
      ../../game/server/ai_movesolver.cpp
      ../../game/server/ai_namespaces.cpp
      ../../game/server/ai_navigator.cpp
      ../../game/server/ai_network.cpp
      ../../game/server/ai_networkmanager.cpp
      ../../game/server/ai_node.cpp
      ../../game/server/ai_pathfinder.cpp
      ../../game/server/ai_planesolver.cpp
      ../../game/server/ai_playerally.cpp
      ../../game/server/ai_relationship.cpp
      ../../game/server/AI_ResponseSystem.cpp
      ../../game/server/ai_route.cpp
      ../../game/server/ai_saverestore.cpp
      ../../game/server/ai_schedule.cpp
      ../../game/server/ai_scriptconditions.cpp
      ../../game/server/ai_senses.cpp
      ../../game/server/ai_sentence.cpp
      ../../game/server/ai_speech.cpp
      ../../game/server/ai_speechfilter.cpp
      ../../game/server/ai_squad.cpp
      ../../game/server/ai_squadslot.cpp
      ../../game/server/ai_tacticalservices.cpp
      ../../game/server/ai_task.cpp
      ../../game/server/ai_trackpather.cpp
      ../../game/server/ai_utils.cpp
      ../../game/server/ai_waypoint.cpp
      ../../game/server/baseanimating.cpp
      ../../game/server/BaseAnimatingOverlay.cpp
      ../../game/server/basecombatcharacter.cpp
      ../../game/server/basecombatweapon.cpp
      ../../game/server/baseentity.cpp
      ../../game/server/baseflex.cpp
      ../../game/server/basemultiplayerplayer.cpp
      ../../game/server/basetempentity.cpp
      ../../game/server/baseviewmodel.cpp
      ../../game/server/base_gameinterface.cpp
      ../../game/server/base_transmit_proxy.cpp
      ../../game/server/bitstring.cpp
      ../../game/server/bmodels.cpp
      ../../game/server/bms/achievementsystem.cpp
      ../../game/server/bms/ai_allymanager.cpp
      ../../game/server/bms/ai_basecolleague.cpp
      ../../game/server/bms/ai_baseflyer.cpp
      ../../game/server/bms/ai_baseheadcrab.cpp
      ../../game/server/bms/ai_basehelicopter.cpp
      ../../game/server/bms/ai_baselandvehicle.cpp
      ../../game/server/bms/ai_basemarine.cpp
      ../../game/server/bms/ai_basesentry.cpp
      ../../game/server/bms/ai_baseswimmer.cpp
      ../../game/server/bms/ai_basezombie.cpp
      ../../game/server/bms/ai_behavior_assault_marine.cpp
      ../../game/server/bms/ai_behavior_assault_shared.cpp
      ../../game/server/bms/ai_behavior_burn.cpp
      ../../game/server/bms/ai_behavior_charge.cpp
      ../../game/server/bms/ai_behavior_chase.cpp
      ../../game/server/bms/ai_behavior_drown.cpp
      ../../game/server/bms/ai_behavior_eat.cpp
      ../../game/server/bms/ai_behavior_fear.cpp
      ../../game/server/bms/ai_behavior_force_leap.cpp
      ../../game/server/bms/ai_behavior_fragevade.cpp
      ../../game/server/bms/ai_behavior_heal.cpp
      ../../game/server/bms/ai_behavior_jump.cpp
      ../../game/server/bms/ai_behavior_makecover.cpp
      ../../game/server/bms/ai_behavior_moveaway.cpp
      ../../game/server/bms/ai_behavior_physbash.cpp
      ../../game/server/bms/ai_behavior_rappel.cpp
      ../../game/server/bms/ai_behavior_taunt.cpp
      ../../game/server/bms/ai_bot_attack.cpp
      ../../game/server/bms/ai_bot_attack_melee.cpp
      ../../game/server/bms/ai_bot_behavior.cpp
      ../../game/server/bms/ai_bot_dead.cpp
      ../../game/server/bms/ai_bot_scenario_monitor.cpp
      ../../game/server/bms/ai_bot_seek_and_destroy.cpp
      ../../game/server/bms/ai_bot_tactical_monitor.cpp
      ../../game/server/bms/ai_goal_throw_prop.cpp
      ../../game/server/bms/ai_motor_track.cpp
      ../../game/server/bms/ai_rotorwash.cpp
      ../../game/server/bms/animated_follower.cpp
      ../../game/server/bms/attackcomponent_base.cpp
      ../../game/server/bms/attackcomponent_blastrain.cpp
      ../../game/server/bms/attackcomponent_psychokinesis.cpp
      ../../game/server/bms/autoaimsystem.cpp
      ../../game/server/bms/behaviortreenode_base.cpp
      ../../game/server/bms/behaviortreenode_composite_base.cpp
      ../../game/server/bms/behaviortreenode_cooldown.cpp
      ../../game/server/bms/behaviortreenode_decorator_base.cpp
      ../../game/server/bms/behaviortreenode_inverter.cpp
      ../../game/server/bms/behaviortreenode_npc_interrupter.cpp
      ../../game/server/bms/behaviortreenode_repeater.cpp
      ../../game/server/bms/behaviortreenode_repeatuntilfail.cpp
      ../../game/server/bms/behaviortreenode_saverestoreoperations.cpp
      ../../game/server/bms/behaviortreenode_selector.cpp
      ../../game/server/bms/behaviortreenode_sequence.cpp
      ../../game/server/bms/behaviortreenode_succeeder.cpp
      ../../game/server/bms/behaviortreenode_timelimit.cpp
      ../../game/server/bms/bms_achievements.cpp
      ../../game/server/bms/bms_auto_map_loader.cpp
      ../../game/server/bms/bms_bot_temp.cpp
      ../../game/server/bms/bms_client.cpp
      ../../game/server/bms/bms_debug_npcs.cpp
      ../../game/server/bms/bms_dm_entityfilter.cpp
      ../../game/server/bms/bms_game_instance_data.cpp
      ../../game/server/bms/bms_gib_manager_server.cpp
      ../../game/server/bms/bms_hitgroup_special.cpp
      ../../game/server/bms/bms_mp_statistics.cpp
      ../../game/server/bms/bms_pickup_controller.cpp
      ../../game/server/bms/bms_player.cpp
      ../../game/server/bms/bms_playermove.cpp
      ../../game/server/bms/bms_tracerbullet.cpp
      ../../game/server/bms/bms_triggers.cpp
      ../../game/server/bms/bm_ambient_generic.cpp
      ../../game/server/bms/bm_eventlog.cpp
      ../../game/server/bms/bm_heatmap.cpp
      ../../game/server/bms/bm_nav_area.cpp
      ../../game/server/bms/bm_nav_file.cpp
      ../../game/server/bms/bm_nav_mesh.cpp
      ../../game/server/bms/bm_nav_mesh_edit.cpp
      ../../game/server/bms/bm_voicemanager.cpp
      ../../game/server/bms/BotAI.cpp
      ../../game/server/bms/BotAIBody.cpp
      ../../game/server/bms/BotAIIntention.cpp
      ../../game/server/bms/BotAILocoMotion.cpp
      ../../game/server/bms/BotAIVision.cpp
      ../../game/server/bms/bot_zombie.cpp
      ../../game/server/bms/chapterunlocksystem.cpp
      ../../game/server/bms/charactersystem.cpp
      ../../game/server/bms/coop/director.cpp
      ../../game/server/bms/coop/director_resource.cpp
      ../../game/server/bms/coop/director_scenario_survival.cpp
      ../../game/server/bms/coop/director_scene_elimination.cpp
      ../../game/server/bms/coop/director_spawners.cpp
      ../../game/server/bms/coop/director_spawn_object.cpp
      ../../game/server/bms/cratespewmanager.cpp
      ../../game/server/bms/dopplereffecthelper.cpp
      ../../game/server/bms/dynamiclighthelper.cpp
      ../../game/server/bms/entity_mp_gamerules.cpp
      ../../game/server/bms/entity_roundstart.cpp
      ../../game/server/bms/entity_roundwin.cpp
      ../../game/server/bms/env_dispenser.cpp
      ../../game/server/bms/env_doppler_emitter.cpp
      ../../game/server/bms/env_gargantua_flame.cpp
      ../../game/server/bms/env_gibshooter.cpp
      ../../game/server/bms/env_gravity.cpp
      ../../game/server/bms/env_holo_emitter.cpp
      ../../game/server/bms/env_introcredits.cpp
      ../../game/server/bms/env_laser.cpp
      ../../game/server/bms/env_mine.cpp
      ../../game/server/bms/env_mortar_launcher.cpp
      ../../game/server/bms/env_mortar_screen.cpp
      ../../game/server/bms/env_particle_beam.cpp
      ../../game/server/bms/env_particle_tesla.cpp
      ../../game/server/bms/env_pinch.cpp
      ../../game/server/bms/env_tram_screen.cpp
      ../../game/server/bms/env_xen_portal.cpp
      ../../game/server/bms/filter_activator_flag.cpp
      ../../game/server/bms/filter_damage_class.cpp
      ../../game/server/bms/func_50cal.cpp
      ../../game/server/bms/func_bm_tracktrain.cpp
      ../../game/server/bms/func_conveyor.cpp
      ../../game/server/bms/func_minefield.cpp
      ../../game/server/bms/func_tow.cpp
      ../../game/server/bms/func_tow_mp.cpp
      ../../game/server/bms/gamesystem_attackprocessor.cpp
      ../../game/server/bms/gamesystem_tacticalawareness.cpp
      ../../game/server/bms/gravityresetter.cpp
      ../../game/server/bms/grenade_apache_rpg.cpp
      ../../game/server/bms/grenade_bolt.cpp
      ../../game/server/bms/grenade_electrocluster.cpp
      ../../game/server/bms/grenade_energy.cpp
      ../../game/server/bms/grenade_frag.cpp
      ../../game/server/bms/grenade_hornet.cpp
      ../../game/server/bms/grenade_mortar.cpp
      ../../game/server/bms/grenade_mp5.cpp
      ../../game/server/bms/grenade_nuke.cpp
      ../../game/server/bms/grenade_rpg.cpp
      ../../game/server/bms/grenade_satchel.cpp
      ../../game/server/bms/grenade_spit.cpp
      ../../game/server/bms/grenade_tank_shell.cpp
      ../../game/server/bms/grenade_thunderball.cpp
      ../../game/server/bms/grenade_tow.cpp
      ../../game/server/bms/grenade_tripmine.cpp
      ../../game/server/bms/GroundBotAI.cpp
      ../../game/server/bms/GroundBotAILocomotion.cpp
      ../../game/server/bms/inboundtramhack.cpp
      ../../game/server/bms/info_dlightmap_update.cpp
      ../../game/server/bms/info_multiplayer_spawn.cpp
      ../../game/server/bms/info_observer_menu.cpp
      ../../game/server/bms/info_stopallsounds.cpp
      ../../game/server/bms/info_target_command_point.cpp
      ../../game/server/bms/info_timescale_controller.cpp
      ../../game/server/bms/item_ammo.cpp
      ../../game/server/bms/item_ammo_box.cpp
      ../../game/server/bms/item_ammo_canister.cpp
      ../../game/server/bms/item_ammo_crate.cpp
      ../../game/server/bms/item_basepickup.cpp
      ../../game/server/bms/item_battery.cpp
      ../../game/server/bms/item_crate.cpp
      ../../game/server/bms/item_healthkit.cpp
      ../../game/server/bms/item_longjump.cpp
      ../../game/server/bms/item_suit.cpp
      ../../game/server/bms/item_syringe.cpp
      ../../game/server/bms/item_tow_missile.cpp
      ../../game/server/bms/item_weapon.cpp
      ../../game/server/bms/logic_parent.cpp
      ../../game/server/bms/logic_playerproxy.cpp
      ../../game/server/bms/misc_dead_hev.cpp
      ../../game/server/bms/misc_marionettist.cpp
      ../../game/server/bms/misc_psychokinesis_projectile.cpp
      ../../game/server/bms/misc_xen_shield.cpp
      ../../game/server/bms/mp_round_time.cpp
      ../../game/server/bms/music_track.cpp
      ../../game/server/bms/npc_alien_controller.cpp
      ../../game/server/bms/npc_alien_grunt.cpp
      ../../game/server/bms/npc_alien_grunt_elite.cpp
      ../../game/server/bms/npc_alien_grunt_melee.cpp
      ../../game/server/bms/npc_alien_slave.cpp
      ../../game/server/bms/npc_apache.cpp
      ../../game/server/bms/npc_baby_headcrab.cpp
      ../../game/server/bms/npc_barnacle.cpp
      ../../game/server/bms/npc_barrel_cactus.cpp
      ../../game/server/bms/npc_beneathticle.cpp
      ../../game/server/bms/npc_boid.cpp
      ../../game/server/bms/npc_bullsquid.cpp
      ../../game/server/bms/npc_gargantua.cpp
      ../../game/server/bms/npc_gman.cpp
      ../../game/server/bms/npc_gonarch.cpp
      ../../game/server/bms/npc_gonarchold.cpp
      ../../game/server/bms/npc_gonarcMortar.cpp
      ../../game/server/bms/npc_grunt_snark_grenade.cpp
      ../../game/server/bms/npc_headcrab.cpp
      ../../game/server/bms/npc_hecu_marine.cpp
      ../../game/server/bms/npc_houndeye.cpp
      ../../game/server/bms/npc_human_assassin.cpp
      ../../game/server/bms/npc_human_commander.cpp
      ../../game/server/bms/npc_human_grenadier.cpp
      ../../game/server/bms/npc_human_grunt.cpp
      ../../game/server/bms/npc_human_medic.cpp
      ../../game/server/bms/npc_human_scientist.cpp
      ../../game/server/bms/npc_human_security.cpp
      ../../game/server/bms/npc_ichthyosaur.cpp
      ../../game/server/bms/npc_leech.cpp
      ../../game/server/bms/npc_nihilanth.cpp
      ../../game/server/bms/npc_nihilanth_pylon.cpp
      ../../game/server/bms/npc_nihiMortars.cpp
      ../../game/server/bms/npc_nihi_animbeam.cpp
      ../../game/server/bms/npc_nihi_Ballz.cpp
      ../../game/server/bms/npc_nihi_portals.cpp
      ../../game/server/bms/npc_nihi_Shield.cpp
      ../../game/server/bms/npc_nihi_teles.cpp
      ../../game/server/bms/npc_osprey.cpp
      ../../game/server/bms/npc_plantlight.cpp
      ../../game/server/bms/npc_protozoan.cpp
      ../../game/server/bms/npc_puffballfungus.cpp
      ../../game/server/bms/npc_sentry_ceiling.cpp
      ../../game/server/bms/npc_sentry_ground.cpp
      ../../game/server/bms/npc_snark.cpp
      ../../game/server/bms/npc_tentacle.cpp
      ../../game/server/bms/npc_vehicle_abrams.cpp
      ../../game/server/bms/npc_vehicle_lav.cpp
      ../../game/server/bms/npc_xentacle.cpp
      ../../game/server/bms/npc_xentree.cpp
      ../../game/server/bms/npc_xenturret.cpp
      ../../game/server/bms/npc_xen_grunt.cpp
      ../../game/server/bms/npc_xontroller.cpp
      ../../game/server/bms/npc_xort.cpp
      ../../game/server/bms/npc_xortEB.cpp
      ../../game/server/bms/npc_zombie_grunt.cpp
      ../../game/server/bms/npc_zombie_hev.cpp
      ../../game/server/bms/npc_zombie_scientist.cpp
      ../../game/server/bms/npc_zombie_security.cpp
      ../../game/server/bms/particleemitterhelper.cpp
      ../../game/server/bms/physicscachesystem.cpp
      ../../game/server/bms/point_weaponstrip.cpp
      ../../game/server/bms/prop_bonemerge.cpp
      ../../game/server/bms/prop_breakable_ragdoll.cpp
      ../../game/server/bms/prop_flare.cpp
      ../../game/server/bms/prop_hev_charger.cpp
      ../../game/server/bms/prop_physics_psychokinesis.cpp
      ../../game/server/bms/prop_qe_surgerybot.cpp
      ../../game/server/bms/prop_retinalscanner.cpp
      ../../game/server/bms/prop_scalable.cpp
      ../../game/server/bms/prop_soda.cpp
      ../../game/server/bms/prop_trains.cpp
      ../../game/server/bms/prop_xen_barrel.cpp
      ../../game/server/bms/prop_xen_grunt_pod.cpp
      ../../game/server/bms/prop_xen_int_barrel.cpp
      ../../game/server/bms/prop_xen_web_burning.cpp
      ../../game/server/bms/squadmanagersystem.cpp
      ../../game/server/bms/targetmotionevent.cpp
      ../../game/server/bms/trigger_lift.cpp
      ../../game/server/bms/trigger_weaponsfire.cpp
      ../../game/server/bms/weapon_gluon.cpp
      ../../game/server/buttons.cpp
      ../../game/server/cbase.cpp
      ../../game/server/client.cpp
      ../../game/server/colorcorrection.cpp
      ../../game/server/colorcorrectionvolume.cpp
      ../../game/server/CommentarySystem.cpp
      ../../game/server/controlentities.cpp
      ../../game/server/cplane.cpp
      ../../game/server/CRagdollMagnet.cpp
      ../../game/server/damagemodifier.cpp
      ../../game/server/doors.cpp
      ../../game/server/dynamiclight.cpp
      ../../game/server/effects.cpp
      ../../game/server/EffectsServer.cpp
      ../../game/server/entityblocker.cpp
      ../../game/server/EntityDissolve.cpp
      ../../game/server/EntityFlame.cpp
      ../../game/server/entitylist.cpp
      ../../game/server/EntityParticleTrail.cpp
      ../../game/server/entity_tools_server.cpp
      ../../game/server/EnvBeam.cpp
      ../../game/server/EnvFade.cpp
      ../../game/server/EnvHudHint.cpp
      ../../game/server/EnvLaser.cpp
      ../../game/server/EnvMessage.cpp
      ../../game/server/envmicrophone.cpp
      ../../game/server/EnvShake.cpp
      ../../game/server/EnvSpark.cpp
      ../../game/server/env_cascade_light.cpp
      ../../game/server/env_debughistory.cpp
      ../../game/server/env_effectsscript.cpp
      ../../game/server/env_entity_maker.cpp
      ../../game/server/env_particlescript.cpp
      ../../game/server/env_player_surface_trigger.cpp
      ../../game/server/env_projectedtexture.cpp
      ../../game/server/env_screenoverlay.cpp
      ../../game/server/env_texturetoggle.cpp
      ../../game/server/env_tonemap_controller.cpp
      ../../game/server/env_zoom.cpp
      ../../game/server/EventLog.cpp
      ../../game/server/event_tempentity_tester.cpp
      ../../game/server/explode.cpp
      ../../game/server/filters.cpp
      ../../game/server/fire.cpp
      ../../game/server/fire_smoke.cpp
      ../../game/server/fish.cpp
      ../../game/server/fogcontroller.cpp
      ../../game/server/fogvolume.cpp
      ../../game/server/fourwheelvehiclephysics.cpp
      ../../game/server/func_areaportal.cpp
      ../../game/server/func_areaportalbase.cpp
      ../../game/server/func_areaportalwindow.cpp
      ../../game/server/func_break.cpp
      ../../game/server/func_breakablesurf.cpp
      ../../game/server/func_dust.cpp
      ../../game/server/func_instance_io_proxy.cpp
      ../../game/server/func_ladder_endpoint.cpp
      ../../game/server/func_lod.cpp
      ../../game/server/func_movelinear.cpp
      ../../game/server/func_occluder.cpp
      ../../game/server/func_reflective_glass.cpp
      ../../game/server/func_smokevolume.cpp
      ../../game/server/game.cpp
      ../../game/server/gamedll_replay.cpp
      ../../game/server/gamehandle.cpp
      ../../game/server/gameinterface.cpp
      ../../game/server/GameStats_BasicStatsFunctions.cpp
      ../../game/server/gametrace_dll.cpp
      ../../game/server/gameweaponmanager.cpp
      ../../game/server/game_ui.cpp
      ../../game/server/genericactor.cpp
      ../../game/server/genericmonster.cpp
      ../../game/server/gib.cpp
      ../../game/server/globals.cpp
      ../../game/server/globalstate.cpp
      ../../game/server/guntarget.cpp
      ../../game/server/hierarchy.cpp
      ../../game/server/hl2/ai_behavior_actbusy.cpp
      ../../game/server/hl2/ai_behavior_functank.cpp
      ../../game/server/hl2/ai_behavior_holster.cpp
      ../../game/server/hl2/ai_behavior_operator.cpp
      ../../game/server/hl2/env_speaker.cpp
      ../../game/server/hl2/env_starfield.cpp
      ../../game/server/hl2/Func_Monitor.cpp
      ../../game/server/hl2/func_tank.cpp
      ../../game/server/hl2/npc_bullseye.cpp
      ../../game/server/hl2/npc_crow.cpp
      ../../game/server/hl2/npc_playercompanion.cpp
      ../../game/server/hl2/proto_sniper.cpp
      ../../game/server/hl2/rotorwash.cpp
      ../../game/server/hl2/script_intro.cpp
      ../../game/server/hl2/te_gaussexplosion.cpp
      ../../game/server/hltvdirector.cpp
      ../../game/server/h_ai.cpp
      ../../game/server/info_camera_link.cpp
      ../../game/server/info_overlay_accessor.cpp
      ../../game/server/init_factory.cpp
      ../../game/server/intermission.cpp
      ../../game/server/item_world.cpp
      ../../game/server/lightglow.cpp
      ../../game/server/lights.cpp
      ../../game/server/logicauto.cpp
      ../../game/server/logicentities.cpp
      ../../game/server/logicrelay.cpp
      ../../game/server/logic_achievement.cpp
      ../../game/server/logic_measure_movement.cpp
      ../../game/server/logic_navigation.cpp
      ../../game/server/mapentities.cpp
      ../../game/server/maprules.cpp
      ../../game/server/MaterialModifyControl.cpp
      ../../game/server/message_entity.cpp
      ../../game/server/modelentities.cpp
      ../../game/server/monstermaker.cpp
      ../../game/server/movehelper_server.cpp
      ../../game/server/movement.cpp
      ../../game/server/movie_explosion.cpp
      ../../game/server/nav_area.cpp
      ../../game/server/nav_colors.cpp
      ../../game/server/nav_edit.cpp
      ../../game/server/nav_entities.cpp
      ../../game/server/nav_file.cpp
      ../../game/server/nav_generate.cpp
      ../../game/server/nav_ladder.cpp
      ../../game/server/nav_merge.cpp
      ../../game/server/nav_mesh.cpp
      ../../game/server/nav_mesh_factory.cpp
      ../../game/server/nav_node.cpp
      ../../game/server/nav_simplify.cpp
      ../../game/server/ndebugoverlay.cpp
      ../../game/server/newlights.cpp
      ../../game/server/newxog.cpp
      ../../game/server/NextBot/NavMeshEntities/func_nav_prerequisite.cpp
      ../../game/server/NextBot/NextBot.cpp
      ../../game/server/NextBot/NextBotBodyInterface.cpp
      ../../game/server/NextBot/NextBotComponentInterface.cpp
      ../../game/server/NextBot/NextBotGroundLocomotion.cpp
      ../../game/server/NextBot/NextBotIntentionInterface.cpp
      ../../game/server/NextBot/NextBotInterface.cpp
      ../../game/server/NextBot/NextBotLocomotionInterface.cpp
      ../../game/server/NextBot/NextBotManager.cpp
      ../../game/server/NextBot/NextBotVisionInterface.cpp
      ../../game/server/NextBot/Path/NextBotChasePath.cpp
      ../../game/server/NextBot/Path/NextBotPath.cpp
      ../../game/server/NextBot/Path/NextBotPathFollow.cpp
      ../../game/server/NextBot/Player/NextBotPlayer.cpp
      ../../game/server/NextBot/Player/NextBotPlayerBody.cpp
      ../../game/server/NextBot/Player/NextBotPlayerLocomotion.cpp
      ../../game/server/NextBot/simple_bot.cpp
      ../../game/server/npc_vehicledriver.cpp
      ../../game/server/particle_fire.cpp
      ../../game/server/particle_light.cpp
      ../../game/server/particle_smokegrenade.cpp
      ../../game/server/particle_system.cpp
      ../../game/server/pathcorner.cpp
      ../../game/server/pathtrack.cpp
      ../../game/server/physconstraint.cpp
      ../../game/server/physics.cpp
      ../../game/server/physics_bone_follower.cpp
      ../../game/server/physics_cannister.cpp
      ../../game/server/physics_fx.cpp
      ../../game/server/physics_impact_damage.cpp
      ../../game/server/physics_main.cpp
      ../../game/server/physics_npc_solver.cpp
      ../../game/server/physics_prop_ragdoll.cpp
      ../../game/server/physobj.cpp
      ../../game/server/phys_controller.cpp
      ../../game/server/plasma.cpp
      ../../game/server/player.cpp
      ../../game/server/playerinfomanager.cpp
      ../../game/server/playerlocaldata.cpp
      ../../game/server/player_command.cpp
      ../../game/server/player_lagcompensation.cpp
      ../../game/server/player_pickup.cpp
      ../../game/server/player_resource.cpp
      ../../game/server/plugin_check.cpp
      ../../game/server/pointanglesensor.cpp
      ../../game/server/PointAngularVelocitySensor.cpp
      ../../game/server/pointhurt.cpp
      ../../game/server/pointteleport.cpp
      ../../game/server/point_camera.cpp
      ../../game/server/point_devshot_camera.cpp
      ../../game/server/point_playermoveconstraint.cpp
      ../../game/server/point_spotlight.cpp
      ../../game/server/point_template.cpp
      ../../game/server/props.cpp
      ../../game/server/RagdollBoogie.cpp
      ../../game/server/ragdoll_manager.cpp
      ../../game/server/recipientfilter.cpp
      ../../game/server/rope.cpp
      ../../game/server/saverestore_gamedll.cpp
      ../../game/server/sceneentity.cpp
      ../../game/server/scratchpad_gamedll_helpers.cpp
      ../../game/server/scripted.cpp
      ../../game/server/scriptedtarget.cpp
      ../../game/server/sendproxy.cpp
      ../../game/server/serverbenchmark_base.cpp
      ../../game/server/ServerNetworkProperty.cpp
      ../../game/server/shadowcontrol.cpp
      ../../game/server/SkyCamera.cpp
      ../../game/server/slideshow_display.cpp
      ../../game/server/smokestack.cpp
      ../../game/server/smoke_trail.cpp
      ../../game/server/sound.cpp
      ../../game/server/soundent.cpp
      ../../game/server/soundscape.cpp
      ../../game/server/soundscape_system.cpp
      ../../game/server/spotlightend.cpp
      ../../game/server/sprite_perfmonitor.cpp
      ../../game/server/stdafx.cpp
      ../../game/server/steamjet.cpp
      ../../game/server/subs.cpp
      ../../game/server/sun.cpp
      ../../game/server/tanktrain.cpp
      ../../game/server/te.cpp
      ../../game/server/team.cpp
      ../../game/server/TemplateEntities.cpp
      ../../game/server/tempmonster.cpp
      ../../game/server/tesla.cpp
      ../../game/server/testfunctions.cpp
      ../../game/server/testtraceline.cpp
      ../../game/server/test_proxytoggle.cpp
      ../../game/server/test_stressentities.cpp
      ../../game/server/textstatsmgr.cpp
      ../../game/server/te_armorricochet.cpp
      ../../game/server/te_basebeam.cpp
      ../../game/server/te_beamentpoint.cpp
      ../../game/server/te_beaments.cpp
      ../../game/server/te_beamfollow.cpp
      ../../game/server/te_beamlaser.cpp
      ../../game/server/te_beampoints.cpp
      ../../game/server/te_beamring.cpp
      ../../game/server/te_beamringpoint.cpp
      ../../game/server/te_beamspline.cpp
      ../../game/server/te_bloodsprite.cpp
      ../../game/server/te_bloodstream.cpp
      ../../game/server/te_breakmodel.cpp
      ../../game/server/te_bspdecal.cpp
      ../../game/server/te_bubbles.cpp
      ../../game/server/te_bubbletrail.cpp
      ../../game/server/te_clientprojectile.cpp
      ../../game/server/te_decal.cpp
      ../../game/server/te_dynamiclight.cpp
      ../../game/server/te_effect_dispatch.cpp
      ../../game/server/te_energysplash.cpp
      ../../game/server/te_explosion.cpp
      ../../game/server/te_fizz.cpp
      ../../game/server/te_footprintdecal.cpp
      ../../game/server/te_glassshatter.cpp
      ../../game/server/te_glowsprite.cpp
      ../../game/server/te_impact.cpp
      ../../game/server/te_killplayerattachments.cpp
      ../../game/server/te_largefunnel.cpp
      ../../game/server/te_muzzleflash.cpp
      ../../game/server/te_particlesystem.cpp
      ../../game/server/te_physicsprop.cpp
      ../../game/server/te_playerdecal.cpp
      ../../game/server/te_projecteddecal.cpp
      ../../game/server/te_showline.cpp
      ../../game/server/te_smoke.cpp
      ../../game/server/te_sparks.cpp
      ../../game/server/te_sprite.cpp
      ../../game/server/te_spritespray.cpp
      ../../game/server/te_worlddecal.cpp
      ../../game/server/timedeventmgr.cpp
      ../../game/server/toolframework_server.cpp
      ../../game/server/trains.cpp
      ../../game/server/triggers.cpp
      ../../game/server/util.cpp
      ../../game/server/variant_t.cpp
      ../../game/server/vehicle_base.cpp
      ../../game/server/vehicle_baseserver.cpp
      ../../game/server/vguiscreen.cpp
      ../../game/server/vote_controller.cpp
      ../../game/server/waterbullet.cpp
      ../../game/server/WaterLODControl.cpp
      ../../game/server/wcedit.cpp
      ../../game/server/weight_button.cpp
      ../../game/server/world.cpp
      ../../game/shared/achievementmgr.cpp
      ../../game/shared/achievement_saverestore.cpp
      ../../game/shared/activitylist.cpp
      ../../game/shared/ammodef.cpp
      ../../game/shared/animation.cpp
      ../../game/shared/baseachievement.cpp
      ../../game/shared/basecombatcharacter_shared.cpp
      ../../game/shared/basecombatweapon_shared.cpp
      ../../game/shared/baseentity_shared.cpp
      ../../game/shared/basegrenade_shared.cpp
      ../../game/shared/baseparticleentity.cpp
      ../../game/shared/baseplayer_shared.cpp
      ../../game/shared/baseprojectile.cpp
      ../../game/shared/baseviewmodel_shared.cpp
      ../../game/shared/base_playeranimstate.cpp
      ../../game/shared/beam_shared.cpp
      ../../game/shared/bms/bms_ammodef.cpp
      ../../game/shared/bms/bms_basedetenator.cpp
      ../../game/shared/bms/bms_basegrenade.cpp
      ../../game/shared/bms/bms_baseprojectile.cpp
      ../../game/shared/bms/bms_gamemovement.cpp
      ../../game/shared/bms/bms_gamevars_shared.cpp
      ../../game/shared/bms/bms_gib_manager_shared.cpp
      ../../game/shared/bms/bms_grstatebase.cpp
      ../../game/shared/bms/bms_intermissionstate.cpp
      ../../game/shared/bms/bms_movedata.cpp
      ../../game/shared/bms/bms_player_shared.cpp
      ../../game/shared/bms/bms_ragdoll_manager.cpp
      ../../game/shared/bms/bms_roundstate.cpp
      ../../game/shared/bms/bms_shareddefs.cpp
      ../../game/shared/bms/bms_shared_utils.cpp
      ../../game/shared/bms/bms_usermessages.cpp
      ../../game/shared/bms/bms_viewmodel.cpp
      ../../game/shared/bms/bms_warmupstate.cpp
      ../../game/shared/bms/bms_weapon_base.cpp
      ../../game/shared/bms/bms_weapon_base_ironsights.cpp
      ../../game/shared/bms/bms_weapon_base_melee.cpp
      ../../game/shared/bms/bms_weapon_base_thrown.cpp
      ../../game/shared/bms/bms_weapon_parser.cpp
      ../../game/shared/bms/bm_ai_depositions.cpp
      ../../game/shared/bms/bm_basecharger.cpp
      ../../game/shared/bms/bm_damage.cpp
      ../../game/shared/bms/bm_healthcharger.cpp
      ../../game/shared/bms/bm_killstreak_announcer.cpp
      ../../game/shared/bms/bm_mp_coop_gamerules.cpp
      ../../game/shared/bms/bm_mp_gamerules.cpp
      ../../game/shared/bms/bm_mp_teamplay_gamerules.cpp
      ../../game/shared/bms/bm_params_manager.cpp
      ../../game/shared/bms/bm_params_player.cpp
      ../../game/shared/bms/bm_params_weapons.cpp
      ../../game/shared/bms/bm_playeranimstate.cpp
      ../../game/shared/bms/bm_sp_gamerules.cpp
      ../../game/shared/bms/bm_suitcharger.cpp
      ../../game/shared/bms/BotAIActivityFlags.cpp
      ../../game/shared/bms/BotAIAnimationLayer.cpp
      ../../game/shared/bms/camera_death.cpp
      ../../game/shared/bms/director_common.cpp
      ../../game/shared/bms/entityinfosystem.cpp
      ../../game/shared/bms/entity_player_base.cpp
      ../../game/shared/bms/env_beam_team.cpp
      ../../game/shared/bms/env_laser_dot.cpp
      ../../game/shared/bms/env_material_timer.cpp
      ../../game/shared/bms/env_sprite_nointerp.cpp
      ../../game/shared/bms/env_sprite_team.cpp
      ../../game/shared/bms/env_xbow_bolt_trail.cpp
      ../../game/shared/bms/func_simpleladder.cpp
      ../../game/shared/bms/hl_gamemovement.cpp
      ../../game/shared/bms/info_teleport_destination.cpp
      ../../game/shared/bms/lensflare.cpp
      ../../game/shared/bms/playercollector.cpp
      ../../game/shared/bms/prop_xen_healingpool.cpp
      ../../game/shared/bms/prop_xen_pushpad.cpp
      ../../game/shared/bms/te_blackmesa_shot.cpp
      ../../game/shared/bms/te_bullet.cpp
      ../../game/shared/bms/te_tau_beam.cpp
      ../../game/shared/bms/trigger_gravity.cpp
      ../../game/shared/bms/trigger_teleport.cpp
      ../../game/shared/bms/weapon_357.cpp
      ../../game/shared/bms/weapon_crossbow.cpp
      ../../game/shared/bms/weapon_crowbar.cpp
      ../../game/shared/bms/weapon_frag.cpp
      ../../game/shared/bms/weapon_glock.cpp
      ../../game/shared/bms/weapon_gluon_shared.cpp
      ../../game/shared/bms/weapon_headcrab.cpp
      ../../game/shared/bms/weapon_hivehand.cpp
      ../../game/shared/bms/weapon_mp5.cpp
      ../../game/shared/bms/weapon_rpg.cpp
      ../../game/shared/bms/weapon_satchel.cpp
      ../../game/shared/bms/weapon_shotgun.cpp
      ../../game/shared/bms/weapon_snark.cpp
      ../../game/shared/bms/weapon_tau.cpp
      ../../game/shared/bms/weapon_tripmine.cpp
      ../../game/shared/collisionproperty.cpp
      ../../game/shared/death_pose.cpp
      ../../game/shared/debugoverlay_shared.cpp
      ../../game/shared/decals.cpp
      ../../game/shared/effect_dispatch_data.cpp
      ../../game/shared/ehandle.cpp
      ../../game/shared/entitylist_base.cpp
      ../../game/shared/EntityParticleTrail_Shared.cpp
      ../../game/shared/env_detail_controller.cpp
      ../../game/shared/env_wind_shared.cpp
      ../../game/shared/eventlist.cpp
      ../../game/shared/func_ladder.cpp
      ../../game/shared/func_movelinear_shared.cpp
      ../../game/shared/gamemovement.cpp
      ../../game/shared/gamerules.cpp
      ../../game/shared/gamerules_register.cpp
      ../../game/shared/GameStats.cpp
      ../../game/shared/gamestringpool.cpp
      ../../game/shared/gamevars_shared.cpp
      ../../game/shared/hintmessage.cpp
      ../../game/shared/hintsystem.cpp
      ../../game/shared/igamesystem.cpp
      ../../game/shared/interval.cpp
      ../../game/shared/mapentities_shared.cpp
      ../../game/shared/ModelSoundsCache.cpp
      ../../game/shared/movevars_shared.cpp
      ../../game/shared/mp_shareddefs.cpp
      ../../game/shared/multiplay_gamerules.cpp
      ../../game/shared/obstacle_pushaway.cpp
      ../../game/shared/particlesystemquery.cpp
      ../../game/shared/particle_parse.cpp
      ../../game/shared/physics_main_shared.cpp
      ../../game/shared/physics_saverestore.cpp
      ../../game/shared/physics_shared.cpp
      ../../game/shared/point_bonusmaps_accessor.cpp
      ../../game/shared/point_posecontroller.cpp
      ../../game/shared/precache_register.cpp
      ../../game/shared/predictableid.cpp
      ../../game/shared/predictioncopy_helpers.cpp
      ../../game/shared/props_shared.cpp
      ../../game/shared/querycache.cpp
      ../../game/shared/ragdoll_shared.cpp
      ../../game/shared/rope_helpers.cpp
      ../../game/shared/saverestore.cpp
      ../../game/shared/SceneCache.cpp
      ../../game/shared/sceneentity_shared.cpp
      ../../game/shared/script_intro_shared.cpp
      ../../game/shared/sequence_Transitioner.cpp
      ../../game/shared/sessionmanager.cpp
      ../../game/shared/sheetsimulator.cpp
      ../../game/shared/simtimer.cpp
      ../../game/shared/singleplay_gamerules.cpp
      ../../game/shared/SoundEmitterSystem.cpp
      ../../game/shared/soundenvelope.cpp
      ../../game/shared/Sprite.cpp
      ../../game/shared/SpriteTrail.cpp
      ../../game/shared/studio_shared.cpp
      ../../game/shared/takedamageinfo.cpp
      ../../game/shared/teamplay_gamerules.cpp
      ../../game/shared/test_ehandle.cpp
      ../../game/shared/usercmd.cpp
      ../../game/shared/usermessages.cpp
      ../../game/shared/util_shared.cpp
      ../../game/shared/vehicle_viewblend_shared.cpp
      ../../game/shared/voice_gamemgr.cpp
      ../../game/shared/weapon_proficiency.cpp
      ../../public/bone_setup.cpp
      ../../public/CharacterFile.cpp
      ../../public/collisionutils.cpp
      ../../public/dt_send.cpp
      ../../public/dt_utlvector_common.cpp
      ../../public/dt_utlvector_send.cpp
      ../../public/editor_sendcommand.cpp
      ../../public/filesystem_helpers.cpp
      ../../public/haptics/haptic_msgs.cpp
      ../../public/interpolatortypes.cpp
      ../../public/keyframe/keyframe.cpp
      ../../public/map_utils.cpp
      ../../public/registry.cpp
      ../../public/rope_physics.cpp
      ../../public/scratchpad3d.cpp
      ../../public/ScratchPadUtils.cpp
      ../../public/server_class.cpp
      ../../public/simple_physics.cpp
      ../../public/SoundParametersInternal.cpp
      ../../public/stringregistry.cpp
      ../../public/studio.cpp
      ../../public/tier0/memoverride.cpp)

# server_srv (server_linux32_srv_bms.mak)
bms_project(server_srv shlib server game/server game/bms/bin/server_srv
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC DEDICATED _POSIX DLLNAME=server
      BINK_VIDEO GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED GAME_DLL VECTOR VERSION_SAFE_STEAM_API_INTERFACES
      _snprintf=use_Q_snprintf_instead SWDS RAD_TELEMETRY_DISABLED HL2_DLL
      USE_NAV_MESH NEXT_BOT GLOWS_ENABLE VPCGAMECAPS=BMS
      SOURCE1=1 VPCGAME=bms _POSIX=1 POSIX=1
      _DLL_EXT=_srv.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ./ ../../game/shared ../../utils/common ../../game/server/NextBot
      ../../game/shared/hl2 ./hl2 ./bms ../../game/shared/bms
    PACKAGES
      STEAM ICONV
    LINKS
      tier1_srv interfaces_srv choreoobjects_srv dmxloader_srv mathlib_srv particles_srv
      tier2_srv tier3_srv libtier0_srv libvstdlib_srv
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../common/language.cpp
      ../../common/randoverride.cpp
      ../../game/server/ai_activity.cpp
      ../../game/server/ai_baseactor.cpp
      ../../game/server/ai_basehumanoid.cpp
      ../../game/server/ai_basenpc.cpp
      ../../game/server/ai_basenpc_flyer.cpp
      ../../game/server/ai_basenpc_flyer_new.cpp
      ../../game/server/ai_basenpc_movement.cpp
      ../../game/server/ai_basenpc_physicsflyer.cpp
      ../../game/server/ai_basenpc_schedule.cpp
      ../../game/server/ai_basenpc_squad.cpp
      ../../game/server/ai_behavior.cpp
      ../../game/server/ai_behavior_follow.cpp
      ../../game/server/ai_behavior_lead.cpp
      ../../game/server/ai_behavior_standoff.cpp
      ../../game/server/ai_blended_movement.cpp
      ../../game/server/ai_concommands.cpp
      ../../game/server/ai_condition.cpp
      ../../game/server/AI_Criteria.cpp
      ../../game/server/ai_default.cpp
      ../../game/server/ai_dynamiclink.cpp
      ../../game/server/ai_event.cpp
      ../../game/server/ai_goalentity.cpp
      ../../game/server/ai_hint.cpp
      ../../game/server/ai_hull.cpp
      ../../game/server/ai_initutils.cpp
      ../../game/server/AI_Interest_Target.cpp
      ../../game/server/ai_link.cpp
      ../../game/server/ai_localnavigator.cpp
      ../../game/server/ai_looktarget.cpp
      ../../game/server/ai_memory.cpp
      ../../game/server/ai_motor.cpp
      ../../game/server/ai_moveprobe.cpp
      ../../game/server/ai_moveshoot.cpp
      ../../game/server/ai_movesolver.cpp
      ../../game/server/ai_namespaces.cpp
      ../../game/server/ai_navigator.cpp
      ../../game/server/ai_network.cpp
      ../../game/server/ai_networkmanager.cpp
      ../../game/server/ai_node.cpp
      ../../game/server/ai_pathfinder.cpp
      ../../game/server/ai_planesolver.cpp
      ../../game/server/ai_playerally.cpp
      ../../game/server/ai_relationship.cpp
      ../../game/server/AI_ResponseSystem.cpp
      ../../game/server/ai_route.cpp
      ../../game/server/ai_saverestore.cpp
      ../../game/server/ai_schedule.cpp
      ../../game/server/ai_scriptconditions.cpp
      ../../game/server/ai_senses.cpp
      ../../game/server/ai_sentence.cpp
      ../../game/server/ai_speech.cpp
      ../../game/server/ai_speechfilter.cpp
      ../../game/server/ai_squad.cpp
      ../../game/server/ai_squadslot.cpp
      ../../game/server/ai_tacticalservices.cpp
      ../../game/server/ai_task.cpp
      ../../game/server/ai_trackpather.cpp
      ../../game/server/ai_utils.cpp
      ../../game/server/ai_waypoint.cpp
      ../../game/server/baseanimating.cpp
      ../../game/server/BaseAnimatingOverlay.cpp
      ../../game/server/basecombatcharacter.cpp
      ../../game/server/basecombatweapon.cpp
      ../../game/server/baseentity.cpp
      ../../game/server/baseflex.cpp
      ../../game/server/basemultiplayerplayer.cpp
      ../../game/server/basetempentity.cpp
      ../../game/server/baseviewmodel.cpp
      ../../game/server/base_gameinterface.cpp
      ../../game/server/base_transmit_proxy.cpp
      ../../game/server/bitstring.cpp
      ../../game/server/bmodels.cpp
      ../../game/server/bms/achievementsystem.cpp
      ../../game/server/bms/ai_allymanager.cpp
      ../../game/server/bms/ai_basecolleague.cpp
      ../../game/server/bms/ai_baseflyer.cpp
      ../../game/server/bms/ai_baseheadcrab.cpp
      ../../game/server/bms/ai_basehelicopter.cpp
      ../../game/server/bms/ai_baselandvehicle.cpp
      ../../game/server/bms/ai_basemarine.cpp
      ../../game/server/bms/ai_basesentry.cpp
      ../../game/server/bms/ai_baseswimmer.cpp
      ../../game/server/bms/ai_basezombie.cpp
      ../../game/server/bms/ai_behavior_assault_marine.cpp
      ../../game/server/bms/ai_behavior_assault_shared.cpp
      ../../game/server/bms/ai_behavior_burn.cpp
      ../../game/server/bms/ai_behavior_charge.cpp
      ../../game/server/bms/ai_behavior_chase.cpp
      ../../game/server/bms/ai_behavior_drown.cpp
      ../../game/server/bms/ai_behavior_eat.cpp
      ../../game/server/bms/ai_behavior_fear.cpp
      ../../game/server/bms/ai_behavior_force_leap.cpp
      ../../game/server/bms/ai_behavior_fragevade.cpp
      ../../game/server/bms/ai_behavior_heal.cpp
      ../../game/server/bms/ai_behavior_jump.cpp
      ../../game/server/bms/ai_behavior_makecover.cpp
      ../../game/server/bms/ai_behavior_moveaway.cpp
      ../../game/server/bms/ai_behavior_physbash.cpp
      ../../game/server/bms/ai_behavior_rappel.cpp
      ../../game/server/bms/ai_behavior_taunt.cpp
      ../../game/server/bms/ai_bot_attack.cpp
      ../../game/server/bms/ai_bot_attack_melee.cpp
      ../../game/server/bms/ai_bot_behavior.cpp
      ../../game/server/bms/ai_bot_dead.cpp
      ../../game/server/bms/ai_bot_scenario_monitor.cpp
      ../../game/server/bms/ai_bot_seek_and_destroy.cpp
      ../../game/server/bms/ai_bot_tactical_monitor.cpp
      ../../game/server/bms/ai_goal_throw_prop.cpp
      ../../game/server/bms/ai_motor_track.cpp
      ../../game/server/bms/ai_rotorwash.cpp
      ../../game/server/bms/animated_follower.cpp
      ../../game/server/bms/attackcomponent_base.cpp
      ../../game/server/bms/attackcomponent_blastrain.cpp
      ../../game/server/bms/attackcomponent_psychokinesis.cpp
      ../../game/server/bms/autoaimsystem.cpp
      ../../game/server/bms/behaviortreenode_base.cpp
      ../../game/server/bms/behaviortreenode_composite_base.cpp
      ../../game/server/bms/behaviortreenode_cooldown.cpp
      ../../game/server/bms/behaviortreenode_decorator_base.cpp
      ../../game/server/bms/behaviortreenode_inverter.cpp
      ../../game/server/bms/behaviortreenode_npc_interrupter.cpp
      ../../game/server/bms/behaviortreenode_repeater.cpp
      ../../game/server/bms/behaviortreenode_repeatuntilfail.cpp
      ../../game/server/bms/behaviortreenode_saverestoreoperations.cpp
      ../../game/server/bms/behaviortreenode_selector.cpp
      ../../game/server/bms/behaviortreenode_sequence.cpp
      ../../game/server/bms/behaviortreenode_succeeder.cpp
      ../../game/server/bms/behaviortreenode_timelimit.cpp
      ../../game/server/bms/bms_achievements.cpp
      ../../game/server/bms/bms_auto_map_loader.cpp
      ../../game/server/bms/bms_bot_temp.cpp
      ../../game/server/bms/bms_client.cpp
      ../../game/server/bms/bms_debug_npcs.cpp
      ../../game/server/bms/bms_dm_entityfilter.cpp
      ../../game/server/bms/bms_game_instance_data.cpp
      ../../game/server/bms/bms_gib_manager_server.cpp
      ../../game/server/bms/bms_hitgroup_special.cpp
      ../../game/server/bms/bms_mp_statistics.cpp
      ../../game/server/bms/bms_pickup_controller.cpp
      ../../game/server/bms/bms_player.cpp
      ../../game/server/bms/bms_playermove.cpp
      ../../game/server/bms/bms_tracerbullet.cpp
      ../../game/server/bms/bms_triggers.cpp
      ../../game/server/bms/bm_ambient_generic.cpp
      ../../game/server/bms/bm_eventlog.cpp
      ../../game/server/bms/bm_heatmap.cpp
      ../../game/server/bms/bm_nav_area.cpp
      ../../game/server/bms/bm_nav_file.cpp
      ../../game/server/bms/bm_nav_mesh.cpp
      ../../game/server/bms/bm_nav_mesh_edit.cpp
      ../../game/server/bms/bm_voicemanager.cpp
      ../../game/server/bms/BotAI.cpp
      ../../game/server/bms/BotAIBody.cpp
      ../../game/server/bms/BotAIIntention.cpp
      ../../game/server/bms/BotAILocoMotion.cpp
      ../../game/server/bms/BotAIVision.cpp
      ../../game/server/bms/bot_zombie.cpp
      ../../game/server/bms/chapterunlocksystem.cpp
      ../../game/server/bms/charactersystem.cpp
      ../../game/server/bms/coop/director.cpp
      ../../game/server/bms/coop/director_resource.cpp
      ../../game/server/bms/coop/director_scenario_survival.cpp
      ../../game/server/bms/coop/director_scene_elimination.cpp
      ../../game/server/bms/coop/director_spawners.cpp
      ../../game/server/bms/coop/director_spawn_object.cpp
      ../../game/server/bms/cratespewmanager.cpp
      ../../game/server/bms/dopplereffecthelper.cpp
      ../../game/server/bms/dynamiclighthelper.cpp
      ../../game/server/bms/entity_mp_gamerules.cpp
      ../../game/server/bms/entity_roundstart.cpp
      ../../game/server/bms/entity_roundwin.cpp
      ../../game/server/bms/env_dispenser.cpp
      ../../game/server/bms/env_doppler_emitter.cpp
      ../../game/server/bms/env_gargantua_flame.cpp
      ../../game/server/bms/env_gibshooter.cpp
      ../../game/server/bms/env_gravity.cpp
      ../../game/server/bms/env_holo_emitter.cpp
      ../../game/server/bms/env_introcredits.cpp
      ../../game/server/bms/env_laser.cpp
      ../../game/server/bms/env_mine.cpp
      ../../game/server/bms/env_mortar_launcher.cpp
      ../../game/server/bms/env_mortar_screen.cpp
      ../../game/server/bms/env_particle_beam.cpp
      ../../game/server/bms/env_particle_tesla.cpp
      ../../game/server/bms/env_pinch.cpp
      ../../game/server/bms/env_tram_screen.cpp
      ../../game/server/bms/env_xen_portal.cpp
      ../../game/server/bms/filter_activator_flag.cpp
      ../../game/server/bms/filter_damage_class.cpp
      ../../game/server/bms/func_50cal.cpp
      ../../game/server/bms/func_bm_tracktrain.cpp
      ../../game/server/bms/func_conveyor.cpp
      ../../game/server/bms/func_minefield.cpp
      ../../game/server/bms/func_tow.cpp
      ../../game/server/bms/func_tow_mp.cpp
      ../../game/server/bms/gamesystem_attackprocessor.cpp
      ../../game/server/bms/gamesystem_tacticalawareness.cpp
      ../../game/server/bms/gravityresetter.cpp
      ../../game/server/bms/grenade_apache_rpg.cpp
      ../../game/server/bms/grenade_bolt.cpp
      ../../game/server/bms/grenade_electrocluster.cpp
      ../../game/server/bms/grenade_energy.cpp
      ../../game/server/bms/grenade_frag.cpp
      ../../game/server/bms/grenade_hornet.cpp
      ../../game/server/bms/grenade_mortar.cpp
      ../../game/server/bms/grenade_mp5.cpp
      ../../game/server/bms/grenade_nuke.cpp
      ../../game/server/bms/grenade_rpg.cpp
      ../../game/server/bms/grenade_satchel.cpp
      ../../game/server/bms/grenade_spit.cpp
      ../../game/server/bms/grenade_tank_shell.cpp
      ../../game/server/bms/grenade_thunderball.cpp
      ../../game/server/bms/grenade_tow.cpp
      ../../game/server/bms/grenade_tripmine.cpp
      ../../game/server/bms/GroundBotAI.cpp
      ../../game/server/bms/GroundBotAILocomotion.cpp
      ../../game/server/bms/inboundtramhack.cpp
      ../../game/server/bms/info_dlightmap_update.cpp
      ../../game/server/bms/info_multiplayer_spawn.cpp
      ../../game/server/bms/info_observer_menu.cpp
      ../../game/server/bms/info_stopallsounds.cpp
      ../../game/server/bms/info_target_command_point.cpp
      ../../game/server/bms/info_timescale_controller.cpp
      ../../game/server/bms/item_ammo.cpp
      ../../game/server/bms/item_ammo_box.cpp
      ../../game/server/bms/item_ammo_canister.cpp
      ../../game/server/bms/item_ammo_crate.cpp
      ../../game/server/bms/item_basepickup.cpp
      ../../game/server/bms/item_battery.cpp
      ../../game/server/bms/item_crate.cpp
      ../../game/server/bms/item_healthkit.cpp
      ../../game/server/bms/item_longjump.cpp
      ../../game/server/bms/item_suit.cpp
      ../../game/server/bms/item_syringe.cpp
      ../../game/server/bms/item_tow_missile.cpp
      ../../game/server/bms/item_weapon.cpp
      ../../game/server/bms/logic_parent.cpp
      ../../game/server/bms/logic_playerproxy.cpp
      ../../game/server/bms/misc_dead_hev.cpp
      ../../game/server/bms/misc_marionettist.cpp
      ../../game/server/bms/misc_psychokinesis_projectile.cpp
      ../../game/server/bms/misc_xen_shield.cpp
      ../../game/server/bms/mp_round_time.cpp
      ../../game/server/bms/music_track.cpp
      ../../game/server/bms/npc_alien_controller.cpp
      ../../game/server/bms/npc_alien_grunt.cpp
      ../../game/server/bms/npc_alien_grunt_elite.cpp
      ../../game/server/bms/npc_alien_grunt_melee.cpp
      ../../game/server/bms/npc_alien_slave.cpp
      ../../game/server/bms/npc_apache.cpp
      ../../game/server/bms/npc_baby_headcrab.cpp
      ../../game/server/bms/npc_barnacle.cpp
      ../../game/server/bms/npc_barrel_cactus.cpp
      ../../game/server/bms/npc_beneathticle.cpp
      ../../game/server/bms/npc_boid.cpp
      ../../game/server/bms/npc_bullsquid.cpp
      ../../game/server/bms/npc_gargantua.cpp
      ../../game/server/bms/npc_gman.cpp
      ../../game/server/bms/npc_gonarch.cpp
      ../../game/server/bms/npc_gonarchold.cpp
      ../../game/server/bms/npc_gonarcMortar.cpp
      ../../game/server/bms/npc_grunt_snark_grenade.cpp
      ../../game/server/bms/npc_headcrab.cpp
      ../../game/server/bms/npc_hecu_marine.cpp
      ../../game/server/bms/npc_houndeye.cpp
      ../../game/server/bms/npc_human_assassin.cpp
      ../../game/server/bms/npc_human_commander.cpp
      ../../game/server/bms/npc_human_grenadier.cpp
      ../../game/server/bms/npc_human_grunt.cpp
      ../../game/server/bms/npc_human_medic.cpp
      ../../game/server/bms/npc_human_scientist.cpp
      ../../game/server/bms/npc_human_security.cpp
      ../../game/server/bms/npc_ichthyosaur.cpp
      ../../game/server/bms/npc_leech.cpp
      ../../game/server/bms/npc_nihilanth.cpp
      ../../game/server/bms/npc_nihilanth_pylon.cpp
      ../../game/server/bms/npc_nihiMortars.cpp
      ../../game/server/bms/npc_nihi_animbeam.cpp
      ../../game/server/bms/npc_nihi_Ballz.cpp
      ../../game/server/bms/npc_nihi_portals.cpp
      ../../game/server/bms/npc_nihi_Shield.cpp
      ../../game/server/bms/npc_nihi_teles.cpp
      ../../game/server/bms/npc_osprey.cpp
      ../../game/server/bms/npc_plantlight.cpp
      ../../game/server/bms/npc_protozoan.cpp
      ../../game/server/bms/npc_puffballfungus.cpp
      ../../game/server/bms/npc_sentry_ceiling.cpp
      ../../game/server/bms/npc_sentry_ground.cpp
      ../../game/server/bms/npc_snark.cpp
      ../../game/server/bms/npc_tentacle.cpp
      ../../game/server/bms/npc_vehicle_abrams.cpp
      ../../game/server/bms/npc_vehicle_lav.cpp
      ../../game/server/bms/npc_xentacle.cpp
      ../../game/server/bms/npc_xentree.cpp
      ../../game/server/bms/npc_xenturret.cpp
      ../../game/server/bms/npc_xen_grunt.cpp
      ../../game/server/bms/npc_xontroller.cpp
      ../../game/server/bms/npc_xort.cpp
      ../../game/server/bms/npc_xortEB.cpp
      ../../game/server/bms/npc_zombie_grunt.cpp
      ../../game/server/bms/npc_zombie_hev.cpp
      ../../game/server/bms/npc_zombie_scientist.cpp
      ../../game/server/bms/npc_zombie_security.cpp
      ../../game/server/bms/particleemitterhelper.cpp
      ../../game/server/bms/physicscachesystem.cpp
      ../../game/server/bms/point_weaponstrip.cpp
      ../../game/server/bms/prop_bonemerge.cpp
      ../../game/server/bms/prop_breakable_ragdoll.cpp
      ../../game/server/bms/prop_flare.cpp
      ../../game/server/bms/prop_hev_charger.cpp
      ../../game/server/bms/prop_physics_psychokinesis.cpp
      ../../game/server/bms/prop_qe_surgerybot.cpp
      ../../game/server/bms/prop_retinalscanner.cpp
      ../../game/server/bms/prop_scalable.cpp
      ../../game/server/bms/prop_soda.cpp
      ../../game/server/bms/prop_trains.cpp
      ../../game/server/bms/prop_xen_barrel.cpp
      ../../game/server/bms/prop_xen_grunt_pod.cpp
      ../../game/server/bms/prop_xen_int_barrel.cpp
      ../../game/server/bms/prop_xen_web_burning.cpp
      ../../game/server/bms/squadmanagersystem.cpp
      ../../game/server/bms/targetmotionevent.cpp
      ../../game/server/bms/trigger_lift.cpp
      ../../game/server/bms/trigger_weaponsfire.cpp
      ../../game/server/bms/weapon_gluon.cpp
      ../../game/server/buttons.cpp
      ../../game/server/cbase.cpp
      ../../game/server/client.cpp
      ../../game/server/colorcorrection.cpp
      ../../game/server/colorcorrectionvolume.cpp
      ../../game/server/CommentarySystem.cpp
      ../../game/server/controlentities.cpp
      ../../game/server/cplane.cpp
      ../../game/server/CRagdollMagnet.cpp
      ../../game/server/damagemodifier.cpp
      ../../game/server/doors.cpp
      ../../game/server/dynamiclight.cpp
      ../../game/server/effects.cpp
      ../../game/server/EffectsServer.cpp
      ../../game/server/entityblocker.cpp
      ../../game/server/EntityDissolve.cpp
      ../../game/server/EntityFlame.cpp
      ../../game/server/entitylist.cpp
      ../../game/server/EntityParticleTrail.cpp
      ../../game/server/entity_tools_server.cpp
      ../../game/server/EnvBeam.cpp
      ../../game/server/EnvFade.cpp
      ../../game/server/EnvHudHint.cpp
      ../../game/server/EnvLaser.cpp
      ../../game/server/EnvMessage.cpp
      ../../game/server/envmicrophone.cpp
      ../../game/server/EnvShake.cpp
      ../../game/server/EnvSpark.cpp
      ../../game/server/env_cascade_light.cpp
      ../../game/server/env_debughistory.cpp
      ../../game/server/env_effectsscript.cpp
      ../../game/server/env_entity_maker.cpp
      ../../game/server/env_particlescript.cpp
      ../../game/server/env_player_surface_trigger.cpp
      ../../game/server/env_projectedtexture.cpp
      ../../game/server/env_screenoverlay.cpp
      ../../game/server/env_texturetoggle.cpp
      ../../game/server/env_tonemap_controller.cpp
      ../../game/server/env_zoom.cpp
      ../../game/server/EventLog.cpp
      ../../game/server/event_tempentity_tester.cpp
      ../../game/server/explode.cpp
      ../../game/server/filters.cpp
      ../../game/server/fire.cpp
      ../../game/server/fire_smoke.cpp
      ../../game/server/fish.cpp
      ../../game/server/fogcontroller.cpp
      ../../game/server/fogvolume.cpp
      ../../game/server/fourwheelvehiclephysics.cpp
      ../../game/server/func_areaportal.cpp
      ../../game/server/func_areaportalbase.cpp
      ../../game/server/func_areaportalwindow.cpp
      ../../game/server/func_break.cpp
      ../../game/server/func_breakablesurf.cpp
      ../../game/server/func_dust.cpp
      ../../game/server/func_instance_io_proxy.cpp
      ../../game/server/func_ladder_endpoint.cpp
      ../../game/server/func_lod.cpp
      ../../game/server/func_movelinear.cpp
      ../../game/server/func_occluder.cpp
      ../../game/server/func_reflective_glass.cpp
      ../../game/server/func_smokevolume.cpp
      ../../game/server/game.cpp
      ../../game/server/gamedll_replay.cpp
      ../../game/server/gamehandle.cpp
      ../../game/server/gameinterface.cpp
      ../../game/server/GameStats_BasicStatsFunctions.cpp
      ../../game/server/gametrace_dll.cpp
      ../../game/server/gameweaponmanager.cpp
      ../../game/server/game_ui.cpp
      ../../game/server/genericactor.cpp
      ../../game/server/genericmonster.cpp
      ../../game/server/gib.cpp
      ../../game/server/globals.cpp
      ../../game/server/globalstate.cpp
      ../../game/server/guntarget.cpp
      ../../game/server/hierarchy.cpp
      ../../game/server/hl2/ai_behavior_actbusy.cpp
      ../../game/server/hl2/ai_behavior_functank.cpp
      ../../game/server/hl2/ai_behavior_holster.cpp
      ../../game/server/hl2/ai_behavior_operator.cpp
      ../../game/server/hl2/env_speaker.cpp
      ../../game/server/hl2/env_starfield.cpp
      ../../game/server/hl2/Func_Monitor.cpp
      ../../game/server/hl2/func_tank.cpp
      ../../game/server/hl2/npc_bullseye.cpp
      ../../game/server/hl2/npc_crow.cpp
      ../../game/server/hl2/npc_playercompanion.cpp
      ../../game/server/hl2/proto_sniper.cpp
      ../../game/server/hl2/rotorwash.cpp
      ../../game/server/hl2/script_intro.cpp
      ../../game/server/hl2/te_gaussexplosion.cpp
      ../../game/server/hltvdirector.cpp
      ../../game/server/h_ai.cpp
      ../../game/server/info_camera_link.cpp
      ../../game/server/info_overlay_accessor.cpp
      ../../game/server/init_factory.cpp
      ../../game/server/intermission.cpp
      ../../game/server/item_world.cpp
      ../../game/server/lightglow.cpp
      ../../game/server/lights.cpp
      ../../game/server/logicauto.cpp
      ../../game/server/logicentities.cpp
      ../../game/server/logicrelay.cpp
      ../../game/server/logic_achievement.cpp
      ../../game/server/logic_measure_movement.cpp
      ../../game/server/logic_navigation.cpp
      ../../game/server/mapentities.cpp
      ../../game/server/maprules.cpp
      ../../game/server/MaterialModifyControl.cpp
      ../../game/server/message_entity.cpp
      ../../game/server/modelentities.cpp
      ../../game/server/monstermaker.cpp
      ../../game/server/movehelper_server.cpp
      ../../game/server/movement.cpp
      ../../game/server/movie_explosion.cpp
      ../../game/server/nav_area.cpp
      ../../game/server/nav_colors.cpp
      ../../game/server/nav_edit.cpp
      ../../game/server/nav_entities.cpp
      ../../game/server/nav_file.cpp
      ../../game/server/nav_generate.cpp
      ../../game/server/nav_ladder.cpp
      ../../game/server/nav_merge.cpp
      ../../game/server/nav_mesh.cpp
      ../../game/server/nav_mesh_factory.cpp
      ../../game/server/nav_node.cpp
      ../../game/server/nav_simplify.cpp
      ../../game/server/ndebugoverlay.cpp
      ../../game/server/newlights.cpp
      ../../game/server/newxog.cpp
      ../../game/server/NextBot/NavMeshEntities/func_nav_prerequisite.cpp
      ../../game/server/NextBot/NextBot.cpp
      ../../game/server/NextBot/NextBotBodyInterface.cpp
      ../../game/server/NextBot/NextBotComponentInterface.cpp
      ../../game/server/NextBot/NextBotGroundLocomotion.cpp
      ../../game/server/NextBot/NextBotIntentionInterface.cpp
      ../../game/server/NextBot/NextBotInterface.cpp
      ../../game/server/NextBot/NextBotLocomotionInterface.cpp
      ../../game/server/NextBot/NextBotManager.cpp
      ../../game/server/NextBot/NextBotVisionInterface.cpp
      ../../game/server/NextBot/Path/NextBotChasePath.cpp
      ../../game/server/NextBot/Path/NextBotPath.cpp
      ../../game/server/NextBot/Path/NextBotPathFollow.cpp
      ../../game/server/NextBot/Player/NextBotPlayer.cpp
      ../../game/server/NextBot/Player/NextBotPlayerBody.cpp
      ../../game/server/NextBot/Player/NextBotPlayerLocomotion.cpp
      ../../game/server/NextBot/simple_bot.cpp
      ../../game/server/npc_vehicledriver.cpp
      ../../game/server/particle_fire.cpp
      ../../game/server/particle_light.cpp
      ../../game/server/particle_smokegrenade.cpp
      ../../game/server/particle_system.cpp
      ../../game/server/pathcorner.cpp
      ../../game/server/pathtrack.cpp
      ../../game/server/physconstraint.cpp
      ../../game/server/physics.cpp
      ../../game/server/physics_bone_follower.cpp
      ../../game/server/physics_cannister.cpp
      ../../game/server/physics_fx.cpp
      ../../game/server/physics_impact_damage.cpp
      ../../game/server/physics_main.cpp
      ../../game/server/physics_npc_solver.cpp
      ../../game/server/physics_prop_ragdoll.cpp
      ../../game/server/physobj.cpp
      ../../game/server/phys_controller.cpp
      ../../game/server/plasma.cpp
      ../../game/server/player.cpp
      ../../game/server/playerinfomanager.cpp
      ../../game/server/playerlocaldata.cpp
      ../../game/server/player_command.cpp
      ../../game/server/player_lagcompensation.cpp
      ../../game/server/player_pickup.cpp
      ../../game/server/player_resource.cpp
      ../../game/server/plugin_check.cpp
      ../../game/server/pointanglesensor.cpp
      ../../game/server/PointAngularVelocitySensor.cpp
      ../../game/server/pointhurt.cpp
      ../../game/server/pointteleport.cpp
      ../../game/server/point_camera.cpp
      ../../game/server/point_devshot_camera.cpp
      ../../game/server/point_playermoveconstraint.cpp
      ../../game/server/point_spotlight.cpp
      ../../game/server/point_template.cpp
      ../../game/server/props.cpp
      ../../game/server/RagdollBoogie.cpp
      ../../game/server/ragdoll_manager.cpp
      ../../game/server/recipientfilter.cpp
      ../../game/server/rope.cpp
      ../../game/server/saverestore_gamedll.cpp
      ../../game/server/sceneentity.cpp
      ../../game/server/scratchpad_gamedll_helpers.cpp
      ../../game/server/scripted.cpp
      ../../game/server/scriptedtarget.cpp
      ../../game/server/sendproxy.cpp
      ../../game/server/serverbenchmark_base.cpp
      ../../game/server/ServerNetworkProperty.cpp
      ../../game/server/shadowcontrol.cpp
      ../../game/server/SkyCamera.cpp
      ../../game/server/slideshow_display.cpp
      ../../game/server/smokestack.cpp
      ../../game/server/smoke_trail.cpp
      ../../game/server/sound.cpp
      ../../game/server/soundent.cpp
      ../../game/server/soundscape.cpp
      ../../game/server/soundscape_system.cpp
      ../../game/server/spotlightend.cpp
      ../../game/server/sprite_perfmonitor.cpp
      ../../game/server/stdafx.cpp
      ../../game/server/steamjet.cpp
      ../../game/server/subs.cpp
      ../../game/server/sun.cpp
      ../../game/server/tanktrain.cpp
      ../../game/server/te.cpp
      ../../game/server/team.cpp
      ../../game/server/TemplateEntities.cpp
      ../../game/server/tempmonster.cpp
      ../../game/server/tesla.cpp
      ../../game/server/testfunctions.cpp
      ../../game/server/testtraceline.cpp
      ../../game/server/test_proxytoggle.cpp
      ../../game/server/test_stressentities.cpp
      ../../game/server/textstatsmgr.cpp
      ../../game/server/te_armorricochet.cpp
      ../../game/server/te_basebeam.cpp
      ../../game/server/te_beamentpoint.cpp
      ../../game/server/te_beaments.cpp
      ../../game/server/te_beamfollow.cpp
      ../../game/server/te_beamlaser.cpp
      ../../game/server/te_beampoints.cpp
      ../../game/server/te_beamring.cpp
      ../../game/server/te_beamringpoint.cpp
      ../../game/server/te_beamspline.cpp
      ../../game/server/te_bloodsprite.cpp
      ../../game/server/te_bloodstream.cpp
      ../../game/server/te_breakmodel.cpp
      ../../game/server/te_bspdecal.cpp
      ../../game/server/te_bubbles.cpp
      ../../game/server/te_bubbletrail.cpp
      ../../game/server/te_clientprojectile.cpp
      ../../game/server/te_decal.cpp
      ../../game/server/te_dynamiclight.cpp
      ../../game/server/te_effect_dispatch.cpp
      ../../game/server/te_energysplash.cpp
      ../../game/server/te_explosion.cpp
      ../../game/server/te_fizz.cpp
      ../../game/server/te_footprintdecal.cpp
      ../../game/server/te_glassshatter.cpp
      ../../game/server/te_glowsprite.cpp
      ../../game/server/te_impact.cpp
      ../../game/server/te_killplayerattachments.cpp
      ../../game/server/te_largefunnel.cpp
      ../../game/server/te_muzzleflash.cpp
      ../../game/server/te_particlesystem.cpp
      ../../game/server/te_physicsprop.cpp
      ../../game/server/te_playerdecal.cpp
      ../../game/server/te_projecteddecal.cpp
      ../../game/server/te_showline.cpp
      ../../game/server/te_smoke.cpp
      ../../game/server/te_sparks.cpp
      ../../game/server/te_sprite.cpp
      ../../game/server/te_spritespray.cpp
      ../../game/server/te_worlddecal.cpp
      ../../game/server/timedeventmgr.cpp
      ../../game/server/toolframework_server.cpp
      ../../game/server/trains.cpp
      ../../game/server/triggers.cpp
      ../../game/server/util.cpp
      ../../game/server/variant_t.cpp
      ../../game/server/vehicle_base.cpp
      ../../game/server/vehicle_baseserver.cpp
      ../../game/server/vguiscreen.cpp
      ../../game/server/vote_controller.cpp
      ../../game/server/waterbullet.cpp
      ../../game/server/WaterLODControl.cpp
      ../../game/server/wcedit.cpp
      ../../game/server/weight_button.cpp
      ../../game/server/world.cpp
      ../../game/shared/achievementmgr.cpp
      ../../game/shared/achievement_saverestore.cpp
      ../../game/shared/activitylist.cpp
      ../../game/shared/ammodef.cpp
      ../../game/shared/animation.cpp
      ../../game/shared/baseachievement.cpp
      ../../game/shared/basecombatcharacter_shared.cpp
      ../../game/shared/basecombatweapon_shared.cpp
      ../../game/shared/baseentity_shared.cpp
      ../../game/shared/basegrenade_shared.cpp
      ../../game/shared/baseparticleentity.cpp
      ../../game/shared/baseplayer_shared.cpp
      ../../game/shared/baseprojectile.cpp
      ../../game/shared/baseviewmodel_shared.cpp
      ../../game/shared/base_playeranimstate.cpp
      ../../game/shared/beam_shared.cpp
      ../../game/shared/bms/bms_ammodef.cpp
      ../../game/shared/bms/bms_basedetenator.cpp
      ../../game/shared/bms/bms_basegrenade.cpp
      ../../game/shared/bms/bms_baseprojectile.cpp
      ../../game/shared/bms/bms_gamemovement.cpp
      ../../game/shared/bms/bms_gamevars_shared.cpp
      ../../game/shared/bms/bms_gib_manager_shared.cpp
      ../../game/shared/bms/bms_grstatebase.cpp
      ../../game/shared/bms/bms_intermissionstate.cpp
      ../../game/shared/bms/bms_movedata.cpp
      ../../game/shared/bms/bms_player_shared.cpp
      ../../game/shared/bms/bms_ragdoll_manager.cpp
      ../../game/shared/bms/bms_roundstate.cpp
      ../../game/shared/bms/bms_shareddefs.cpp
      ../../game/shared/bms/bms_shared_utils.cpp
      ../../game/shared/bms/bms_usermessages.cpp
      ../../game/shared/bms/bms_viewmodel.cpp
      ../../game/shared/bms/bms_warmupstate.cpp
      ../../game/shared/bms/bms_weapon_base.cpp
      ../../game/shared/bms/bms_weapon_base_ironsights.cpp
      ../../game/shared/bms/bms_weapon_base_melee.cpp
      ../../game/shared/bms/bms_weapon_base_thrown.cpp
      ../../game/shared/bms/bms_weapon_parser.cpp
      ../../game/shared/bms/bm_ai_depositions.cpp
      ../../game/shared/bms/bm_basecharger.cpp
      ../../game/shared/bms/bm_damage.cpp
      ../../game/shared/bms/bm_healthcharger.cpp
      ../../game/shared/bms/bm_killstreak_announcer.cpp
      ../../game/shared/bms/bm_mp_coop_gamerules.cpp
      ../../game/shared/bms/bm_mp_gamerules.cpp
      ../../game/shared/bms/bm_mp_teamplay_gamerules.cpp
      ../../game/shared/bms/bm_params_manager.cpp
      ../../game/shared/bms/bm_params_player.cpp
      ../../game/shared/bms/bm_params_weapons.cpp
      ../../game/shared/bms/bm_playeranimstate.cpp
      ../../game/shared/bms/bm_sp_gamerules.cpp
      ../../game/shared/bms/bm_suitcharger.cpp
      ../../game/shared/bms/BotAIActivityFlags.cpp
      ../../game/shared/bms/BotAIAnimationLayer.cpp
      ../../game/shared/bms/camera_death.cpp
      ../../game/shared/bms/director_common.cpp
      ../../game/shared/bms/entityinfosystem.cpp
      ../../game/shared/bms/entity_player_base.cpp
      ../../game/shared/bms/env_beam_team.cpp
      ../../game/shared/bms/env_laser_dot.cpp
      ../../game/shared/bms/env_material_timer.cpp
      ../../game/shared/bms/env_sprite_nointerp.cpp
      ../../game/shared/bms/env_sprite_team.cpp
      ../../game/shared/bms/env_xbow_bolt_trail.cpp
      ../../game/shared/bms/func_simpleladder.cpp
      ../../game/shared/bms/hl_gamemovement.cpp
      ../../game/shared/bms/info_teleport_destination.cpp
      ../../game/shared/bms/lensflare.cpp
      ../../game/shared/bms/playercollector.cpp
      ../../game/shared/bms/prop_xen_healingpool.cpp
      ../../game/shared/bms/prop_xen_pushpad.cpp
      ../../game/shared/bms/te_blackmesa_shot.cpp
      ../../game/shared/bms/te_bullet.cpp
      ../../game/shared/bms/te_tau_beam.cpp
      ../../game/shared/bms/trigger_gravity.cpp
      ../../game/shared/bms/trigger_teleport.cpp
      ../../game/shared/bms/weapon_357.cpp
      ../../game/shared/bms/weapon_crossbow.cpp
      ../../game/shared/bms/weapon_crowbar.cpp
      ../../game/shared/bms/weapon_frag.cpp
      ../../game/shared/bms/weapon_glock.cpp
      ../../game/shared/bms/weapon_gluon_shared.cpp
      ../../game/shared/bms/weapon_headcrab.cpp
      ../../game/shared/bms/weapon_hivehand.cpp
      ../../game/shared/bms/weapon_mp5.cpp
      ../../game/shared/bms/weapon_rpg.cpp
      ../../game/shared/bms/weapon_satchel.cpp
      ../../game/shared/bms/weapon_shotgun.cpp
      ../../game/shared/bms/weapon_snark.cpp
      ../../game/shared/bms/weapon_tau.cpp
      ../../game/shared/bms/weapon_tripmine.cpp
      ../../game/shared/collisionproperty.cpp
      ../../game/shared/death_pose.cpp
      ../../game/shared/debugoverlay_shared.cpp
      ../../game/shared/decals.cpp
      ../../game/shared/effect_dispatch_data.cpp
      ../../game/shared/ehandle.cpp
      ../../game/shared/entitylist_base.cpp
      ../../game/shared/EntityParticleTrail_Shared.cpp
      ../../game/shared/env_detail_controller.cpp
      ../../game/shared/env_wind_shared.cpp
      ../../game/shared/eventlist.cpp
      ../../game/shared/func_ladder.cpp
      ../../game/shared/func_movelinear_shared.cpp
      ../../game/shared/gamemovement.cpp
      ../../game/shared/gamerules.cpp
      ../../game/shared/gamerules_register.cpp
      ../../game/shared/GameStats.cpp
      ../../game/shared/gamestringpool.cpp
      ../../game/shared/gamevars_shared.cpp
      ../../game/shared/hintmessage.cpp
      ../../game/shared/hintsystem.cpp
      ../../game/shared/igamesystem.cpp
      ../../game/shared/interval.cpp
      ../../game/shared/mapentities_shared.cpp
      ../../game/shared/ModelSoundsCache.cpp
      ../../game/shared/movevars_shared.cpp
      ../../game/shared/mp_shareddefs.cpp
      ../../game/shared/multiplay_gamerules.cpp
      ../../game/shared/obstacle_pushaway.cpp
      ../../game/shared/particlesystemquery.cpp
      ../../game/shared/particle_parse.cpp
      ../../game/shared/physics_main_shared.cpp
      ../../game/shared/physics_saverestore.cpp
      ../../game/shared/physics_shared.cpp
      ../../game/shared/point_bonusmaps_accessor.cpp
      ../../game/shared/point_posecontroller.cpp
      ../../game/shared/precache_register.cpp
      ../../game/shared/predictableid.cpp
      ../../game/shared/predictioncopy_helpers.cpp
      ../../game/shared/props_shared.cpp
      ../../game/shared/querycache.cpp
      ../../game/shared/ragdoll_shared.cpp
      ../../game/shared/rope_helpers.cpp
      ../../game/shared/saverestore.cpp
      ../../game/shared/SceneCache.cpp
      ../../game/shared/sceneentity_shared.cpp
      ../../game/shared/script_intro_shared.cpp
      ../../game/shared/sequence_Transitioner.cpp
      ../../game/shared/sessionmanager.cpp
      ../../game/shared/sheetsimulator.cpp
      ../../game/shared/simtimer.cpp
      ../../game/shared/singleplay_gamerules.cpp
      ../../game/shared/SoundEmitterSystem.cpp
      ../../game/shared/soundenvelope.cpp
      ../../game/shared/Sprite.cpp
      ../../game/shared/SpriteTrail.cpp
      ../../game/shared/studio_shared.cpp
      ../../game/shared/takedamageinfo.cpp
      ../../game/shared/teamplay_gamerules.cpp
      ../../game/shared/test_ehandle.cpp
      ../../game/shared/usercmd.cpp
      ../../game/shared/usermessages.cpp
      ../../game/shared/util_shared.cpp
      ../../game/shared/vehicle_viewblend_shared.cpp
      ../../game/shared/voice_gamemgr.cpp
      ../../game/shared/weapon_proficiency.cpp
      ../../public/bone_setup.cpp
      ../../public/CharacterFile.cpp
      ../../public/collisionutils.cpp
      ../../public/dt_send.cpp
      ../../public/dt_utlvector_common.cpp
      ../../public/dt_utlvector_send.cpp
      ../../public/editor_sendcommand.cpp
      ../../public/filesystem_helpers.cpp
      ../../public/haptics/haptic_msgs.cpp
      ../../public/interpolatortypes.cpp
      ../../public/keyframe/keyframe.cpp
      ../../public/map_utils.cpp
      ../../public/registry.cpp
      ../../public/rope_physics.cpp
      ../../public/scratchpad3d.cpp
      ../../public/ScratchPadUtils.cpp
      ../../public/server_class.cpp
      ../../public/simple_physics.cpp
      ../../public/SoundParametersInternal.cpp
      ../../public/stringregistry.cpp
      ../../public/studio.cpp
      ../../public/tier0/memoverride.cpp)

# client (client_linux32_bms.mak)
bms_project(client shlib game game/client game/bms/bin/client
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=client BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED NO_STRING_T CLIENT_DLL VECTOR
      VERSION_SAFE_STEAM_API_INTERFACES _snprintf=use_Q_snprintf_instead USE_WEBM_FOR_REPLAY HL2_CLIENT_DLL
      RAD_TELEMETRY_DISABLED NEXT_BOT GLOWS_ENABLE VPCGAMECAPS=BMS
      SOURCE1=1 VPCGAME=bms _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ${BMS_CURL_INCLUDES} ./ ../../common ../../public
      ../../public/tier0 ../../public/tier1 ../../game/client/generated_proto_bms ../../thirdparty/protobuf-2.6.1/src
      ../../vgui2/include ../../vgui2/controls ../../game/shared ./game_controls
      ../../thirdparty/sixensesdk/include ./hl2 ./hl2/elements ../../game/shared/hl2
      ./bms ../../game/shared/bms ${BMS_SDL_INCLUDES}
    PACKAGES
      OPENSSL ZLIB CURL PNG STEAM ICONV
    LINKS
      tier1 interfaces bitmap choreoobjects dmxloader mathlib
      matsys_controls particles tier1 tier2 tier3 vgui_controls
      vtf libjpeg libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../../common/compiledcaptionswap.cpp
      ../../common/imageutils.cpp
      ../../common/language.cpp
      ../../common/randoverride.cpp
      ../../game/client/c_vote_controller.cpp
      ../../game/shared/achievementmgr.cpp
      ../../game/shared/achievements_hlx.cpp
      ../../game/shared/achievement_saverestore.cpp
      ../../game/shared/activitylist.cpp
      ../../game/shared/ammodef.cpp
      ../../game/shared/animation.cpp
      ../../game/shared/baseachievement.cpp
      ../../game/shared/basecombatcharacter_shared.cpp
      ../../game/shared/basecombatweapon_shared.cpp
      ../../game/shared/baseentity_shared.cpp
      ../../game/shared/basegrenade_shared.cpp
      ../../game/shared/baseparticleentity.cpp
      ../../game/shared/baseplayer_shared.cpp
      ../../game/shared/baseprojectile.cpp
      ../../game/shared/baseviewmodel_shared.cpp
      ../../game/shared/base_playeranimstate.cpp
      ../../game/shared/beam_shared.cpp
      ../../game/shared/bms/bms_ammodef.cpp
      ../../game/shared/bms/bms_basedetenator.cpp
      ../../game/shared/bms/bms_basegrenade.cpp
      ../../game/shared/bms/bms_baseprojectile.cpp
      ../../game/shared/bms/bms_gamemovement.cpp
      ../../game/shared/bms/bms_gamevars_shared.cpp
      ../../game/shared/bms/bms_gib_manager_shared.cpp
      ../../game/shared/bms/bms_grstatebase.cpp
      ../../game/shared/bms/bms_intermissionstate.cpp
      ../../game/shared/bms/bms_movedata.cpp
      ../../game/shared/bms/bms_player_shared.cpp
      ../../game/shared/bms/bms_ragdoll_manager.cpp
      ../../game/shared/bms/bms_roundstate.cpp
      ../../game/shared/bms/bms_shareddefs.cpp
      ../../game/shared/bms/bms_shared_utils.cpp
      ../../game/shared/bms/bms_usermessages.cpp
      ../../game/shared/bms/bms_viewmodel.cpp
      ../../game/shared/bms/bms_warmupstate.cpp
      ../../game/shared/bms/bms_weapon_base.cpp
      ../../game/shared/bms/bms_weapon_base_ironsights.cpp
      ../../game/shared/bms/bms_weapon_base_melee.cpp
      ../../game/shared/bms/bms_weapon_base_thrown.cpp
      ../../game/shared/bms/bms_weapon_parser.cpp
      ../../game/shared/bms/bm_ai_depositions.cpp
      ../../game/shared/bms/bm_basecharger.cpp
      ../../game/shared/bms/bm_damage.cpp
      ../../game/shared/bms/bm_healthcharger.cpp
      ../../game/shared/bms/bm_killstreak_announcer.cpp
      ../../game/shared/bms/bm_mp_coop_gamerules.cpp
      ../../game/shared/bms/bm_mp_gamerules.cpp
      ../../game/shared/bms/bm_mp_teamplay_gamerules.cpp
      ../../game/shared/bms/bm_params_manager.cpp
      ../../game/shared/bms/bm_params_player.cpp
      ../../game/shared/bms/bm_params_weapons.cpp
      ../../game/shared/bms/bm_playeranimstate.cpp
      ../../game/shared/bms/bm_sp_gamerules.cpp
      ../../game/shared/bms/bm_suitcharger.cpp
      ../../game/shared/bms/BotAIActivityFlags.cpp
      ../../game/shared/bms/BotAIAnimationLayer.cpp
      ../../game/shared/bms/camera_death.cpp
      ../../game/shared/bms/director_common.cpp
      ../../game/shared/bms/entity_player_base.cpp
      ../../game/shared/bms/env_beam_team.cpp
      ../../game/shared/bms/env_laser_dot.cpp
      ../../game/shared/bms/env_material_timer.cpp
      ../../game/shared/bms/env_sprite_nointerp.cpp
      ../../game/shared/bms/env_sprite_team.cpp
      ../../game/shared/bms/env_xbow_bolt_trail.cpp
      ../../game/shared/bms/func_simpleladder.cpp
      ../../game/shared/bms/hl_gamemovement.cpp
      ../../game/shared/bms/info_teleport_destination.cpp
      ../../game/shared/bms/lensflare.cpp
      ../../game/shared/bms/prop_xen_healingpool.cpp
      ../../game/shared/bms/prop_xen_pushpad.cpp
      ../../game/shared/bms/te_blackmesa_shot.cpp
      ../../game/shared/bms/te_bullet.cpp
      ../../game/shared/bms/te_tau_beam.cpp
      ../../game/shared/bms/trigger_gravity.cpp
      ../../game/shared/bms/trigger_teleport.cpp
      ../../game/shared/bms/weapon_357.cpp
      ../../game/shared/bms/weapon_crossbow.cpp
      ../../game/shared/bms/weapon_crowbar.cpp
      ../../game/shared/bms/weapon_frag.cpp
      ../../game/shared/bms/weapon_glock.cpp
      ../../game/shared/bms/weapon_gluon_shared.cpp
      ../../game/shared/bms/weapon_headcrab.cpp
      ../../game/shared/bms/weapon_hivehand.cpp
      ../../game/shared/bms/weapon_mp5.cpp
      ../../game/shared/bms/weapon_rpg.cpp
      ../../game/shared/bms/weapon_satchel.cpp
      ../../game/shared/bms/weapon_shotgun.cpp
      ../../game/shared/bms/weapon_snark.cpp
      ../../game/shared/bms/weapon_tau.cpp
      ../../game/shared/bms/weapon_tripmine.cpp
      ../../game/shared/cam_thirdperson.cpp
      ../../game/shared/collisionproperty.cpp
      ../../game/shared/death_pose.cpp
      ../../game/shared/debugoverlay_shared.cpp
      ../../game/shared/decals.cpp
      ../../game/shared/effect_dispatch_data.cpp
      ../../game/shared/ehandle.cpp
      ../../game/shared/entitylist_base.cpp
      ../../game/shared/EntityParticleTrail_Shared.cpp
      ../../game/shared/env_detail_controller.cpp
      ../../game/shared/env_wind_shared.cpp
      ../../game/shared/eventlist.cpp
      ../../game/shared/func_ladder.cpp
      ../../game/shared/func_movelinear_shared.cpp
      ../../game/shared/gamemovement.cpp
      ../../game/shared/gamerules.cpp
      ../../game/shared/gamerules_register.cpp
      ../../game/shared/GameStats.cpp
      ../../game/shared/gamestringpool.cpp
      ../../game/shared/gamevars_shared.cpp
      ../../game/shared/hintmessage.cpp
      ../../game/shared/hintsystem.cpp
      ../../game/shared/igamesystem.cpp
      ../../game/shared/interval.cpp
      ../../game/shared/mapentities_shared.cpp
      ../../game/shared/movevars_shared.cpp
      ../../game/shared/mp_shareddefs.cpp
      ../../game/shared/multiplay_gamerules.cpp
      ../../game/shared/obstacle_pushaway.cpp
      ../../game/shared/particlesystemquery.cpp
      ../../game/shared/particle_parse.cpp
      ../../game/shared/particle_property.cpp
      ../../game/shared/physics_main_shared.cpp
      ../../game/shared/physics_saverestore.cpp
      ../../game/shared/physics_shared.cpp
      ../../game/shared/point_bonusmaps_accessor.cpp
      ../../game/shared/point_posecontroller.cpp
      ../../game/shared/precache_register.cpp
      ../../game/shared/predictableid.cpp
      ../../game/shared/predictioncopy.cpp
      ../../game/shared/props_shared.cpp
      ../../game/shared/ragdoll_shared.cpp
      ../../game/shared/rope_helpers.cpp
      ../../game/shared/saverestore.cpp
      ../../game/shared/sceneentity_shared.cpp
      ../../game/shared/script_intro_shared.cpp
      ../../game/shared/sequence_Transitioner.cpp
      ../../game/shared/sheetsimulator.cpp
      ../../game/shared/simtimer.cpp
      ../../game/shared/singleplay_gamerules.cpp
      ../../game/shared/sixense/sixense_convars.cpp
      ../../game/shared/SoundEmitterSystem.cpp
      ../../game/shared/soundenvelope.cpp
      ../../game/shared/Sprite.cpp
      ../../game/shared/SpriteTrail.cpp
      ../../game/shared/studio_shared.cpp
      ../../game/shared/takedamageinfo.cpp
      ../../game/shared/teamplayroundbased_gamerules.cpp
      ../../game/shared/teamplay_gamerules.cpp
      ../../game/shared/test_ehandle.cpp
      ../../game/shared/usercmd.cpp
      ../../game/shared/usermessages.cpp
      ../../game/shared/util_shared.cpp
      ../../game/shared/vehicle_viewblend_shared.cpp
      ../../game/shared/voice_banmgr.cpp
      ../../game/shared/voice_status.cpp
      ../../public/bone_accessor.cpp
      ../../public/bone_setup.cpp
      ../../public/CharacterFile.cpp
      ../../public/client_class.cpp
      ../../public/collisionutils.cpp
      ../../public/crtmemdebug.cpp
      ../../public/dt_recv.cpp
      ../../public/dt_utlvector_common.cpp
      ../../public/dt_utlvector_recv.cpp
      ../../public/filesystem_helpers.cpp
      ../../public/haptics/haptic_msgs.cpp
      ../../public/interpolatortypes.cpp
      ../../public/jigglebones.cpp
      ../../public/networkvar.cpp
      ../../public/posedebugger.cpp
      ../../public/renamed_recvtable_compat.cpp
      ../../public/rope_physics.cpp
      ../../public/scratchpad3d.cpp
      ../../public/ScratchPadUtils.cpp
      ../../public/sentence.cpp
      ../../public/simple_physics.cpp
      ../../public/SoundParametersInternal.cpp
      ../../public/stringregistry.cpp
      ../../public/studio.cpp
      ../../public/tier0/memoverride.cpp
      ../../public/tools/bonelist.cpp
      ../../public/vallocator.cpp
      ../../public/vgui_controls/vgui_controls.cpp
      achievement_notification_panel.cpp
      alphamaterialproxy.cpp
      animatedentitytextureproxy.cpp
      animatedoffsettextureproxy.cpp
      animatedtextureproxy.cpp
      AnimateSpecificTextureProxy.cpp
      baseanimatedtextureproxy.cpp
      baseclientrendertargets.cpp
      basepresence.cpp
      beamdraw.cpp
      bms/bms_gib_manager_client.cpp
      bms/bms_proxyuimessage.cpp
      bms/bms_in_main.cpp
      bms/coop/c_director_resource.cpp
      bms/c_animated_follower.cpp
      bms/c_bms_clientragdoll.cpp
      bms/c_bms_player.cpp
      bms/c_bm_ambient_generic.cpp
      bms/c_BotAI.cpp
      bms/c_env_gargantua_flame.cpp
      bms/c_env_particle_beam.cpp
      bms/c_env_particle_tesla.cpp
      bms/c_env_pinch.cpp
      bms/c_env_xen_portal.cpp
      bms/c_func_bm_tracktrain.cpp
      bms/c_grenade_hornet.cpp
      bms/c_item_battery.cpp
      bms/c_music_track.cpp
      bms/c_npc_alien_slave.cpp
      bms/c_npc_beneathticle.cpp
      bms/c_npc_gargantua.cpp
      bms/c_npc_gonarch.cpp
      bms/c_npc_human_assassin.cpp
      bms/c_npc_nihilanth.cpp
      bms/c_npc_nihi_animbeam.cpp
      bms/c_npc_nihi_portals.cpp
      bms/c_npc_nihi_Shield.cpp
      bms/c_npc_nihi_teles.cpp
      bms/c_npc_plantlight.cpp
      bms/c_npc_sentry_ground.cpp
      bms/c_npc_xenturret.cpp
      bms/c_npc_xontroller.cpp
      bms/c_npc_xort.cpp
      bms/c_npc_xortEB.cpp
      bms/c_npc_zombie_hev.cpp
      bms/c_prop_hev_charger.cpp
      bms/c_prop_physics_psychokinesis.cpp
      bms/c_prop_trains.cpp
      bms/c_prop_xen_barrel.cpp
      bms/c_prop_xen_grunt_pod.cpp
      bms/c_prop_xen_int_barrel.cpp
      bms/c_prop_xen_web_burning.cpp
      bms/hl2_clientmode.cpp
      bms/hud_chat.cpp
      bms/hud_itempickup.cpp
      bms/init_0002.cpp
      bms/init_0003.cpp
      bms/init_0004_bm_team_markers_enable.cpp
      bms/init_0197_WorkshopImporter001.cpp
      bms/init_0198.cpp
      bms/init_0199.cpp
      bms/init_0203_VClientPrediction002.cpp
      bms/init_0204_ClientRenderTargets001.cpp
      bms/init_0205.cpp
      bms/init_0206_cl_depth_max.cpp
      bms/init_0218_CInfoObserverMenu.cpp
      bms/init_0237_cl_gluon_awesome_dlight.cpp
      bms/init_0238_cl_dlight_manager_debug.cpp
      bms/init_0240_cl_dbg_music_tracks.cpp
      bms/init_0241_cl_hitsounds.cpp
      bms/init_0242.cpp
      bms/init_0243_Impact.cpp
      bms/init_0248_player_airtimer.cpp
      bms/init_0250.cpp
      bms/init_0251.cpp
      bms/init_0252.cpp
      bms/init_0254_AnimCycle_IMaterialProxy003.cpp
      bms/init_0255_RenderColor_IMaterialProxy003.cpp
      bms/init_0256_MaterialCountdown_IMaterialProxy003.cpp
      bms/init_0257_CrossbowCameraProxy_IMaterialProxy003.cpp
      bms/init_0258_cl_mdldetailfx_blood_time.cpp
      bms/init_0259_AssassinCloak_IMaterialProxy003.cpp
      bms/init_0260_HoundeyeCharge_IMaterialProxy003.cpp
      bms/init_0261_BMSPostProcessProxy_IMaterialProxy003.cpp
      bms/init_0262_TauCharge_IMaterialProxy003.cpp
      bms/init_0263_FlashyWeapon_IMaterialProxy003.cpp
      bms/init_0264_bm_sheen_framerate.cpp
      bms/init_0265_r_occlusion_tracker_enabled.cpp
      bms/init_0266_CProp_Flare.cpp
      bms/init_0275_bms_ui_controllerinfo.cpp
      bms/init_0276_ui_character_preview_exposure.cpp
      bms/init_0277_GameConsole004.cpp
      bms/init_0278_ui_leaveserver.cpp
      bms/init_0279.cpp
      bms/init_0280_ui_menu_blur.cpp
      bms/init_0282.cpp
      bms/init_0283.cpp
      bms/init_0284.cpp
      bms/init_0285.cpp
      bms/init_0286.cpp
      bms/init_0287.cpp
      bms/init_0288_bm_load_fade_time.cpp
      bms/init_0289_chooseteam.cpp
      bms/init_0290.cpp
      bms/init_0291.cpp
      bms/init_0292_bms_show_build_info.cpp
      bms/init_0293_cl_observercrosshair.cpp
      bms/init_0294.cpp
      bms/init_0295.cpp
      bms/init_0297.cpp
      bms/init_0298.cpp
      bms/init_0300_hud_hitmarker_enable.cpp
      bms/init_0301_cl_reload_imagecache.cpp
      bms/init_0303.cpp
      bms/init_0304.cpp
      bms/init_0305.cpp
      bms/init_0306_hud_playerinfo_distance.cpp
      bms/init_0308.cpp
      bms/init_0309_cl_debug_mortar_screen.cpp
      bms/init_0310_CTramScreen.cpp
      bms/init_0331_cl_csm_light_radius1.cpp
      bms/init_0533_in_gyro_look_pitch_sensitivity.cpp
      bms/init_0547_le_config_selected_sphere_size.cpp
      bms/loadingscreen_resize.cpp
      bms/tentacle_spine_solver.cpp
      bms/te_brassejectmanager.cpp
      bone_merge_cache.cpp
      camomaterialproxy.cpp
      cdll_bounded_cvars.cpp
      cdll_client_int.cpp
      cdll_util.cpp
      classmap.cpp
      clienteffectprecachesystem.cpp
      cliententitylist.cpp
      clientleafsystem.cpp
      clientmode_shared.cpp
      clientshadowmgr.cpp
      clientsideeffects.cpp
      clientsideeffects_test.cpp
      clientsteamcontext.cpp
      client_factorylist.cpp
      client_thinklist.cpp
      client_virtualreality.cpp
      cl_mat_stub.cpp
      colorcorrectionmgr.cpp
      commentary_modelviewer.cpp
      c_ai_basehumanoid.cpp
      c_ai_basenpc.cpp
      c_baseanimating.cpp
      c_baseanimatingoverlay.cpp
      c_basecombatcharacter.cpp
      c_basecombatweapon.cpp
      c_basedoor.cpp
      c_baseentity.cpp
      c_baseflex.cpp
      c_baseplayer.cpp
      c_basetempentity.cpp
      c_basetoggle.cpp
      c_baseviewmodel.cpp
      c_breakableprop.cpp
      c_colorcorrection.cpp
      c_colorcorrectionvolume.cpp
      c_dynamiclight.cpp
      c_effects.cpp
      c_entitydissolve.cpp
      c_entityparticletrail.cpp
      c_env_cascade_light.cpp
      c_env_fog_controller.cpp
      c_env_particlescript.cpp
      c_env_screenoverlay.cpp
      c_env_tonemap_controller.cpp
      c_fire_smoke.cpp
      c_fish.cpp
      c_func_areaportalwindow.cpp
      c_func_breakablesurf.cpp
      c_func_brush.cpp
      c_func_conveyor.cpp
      c_func_dust.cpp
      c_func_lod.cpp
      c_func_movelinear.cpp
      c_func_occluder.cpp
      c_func_reflective_glass.cpp
      c_func_rotating.cpp
      c_func_smokevolume.cpp
      c_func_tracktrain.cpp
      c_gib.cpp
      c_hairball.cpp
      c_impact_effects.cpp
      c_info_overlay_accessor.cpp
      c_lightglow.cpp
      C_MaterialModifyControl.cpp
      c_movie_explosion.cpp
      c_newlights.cpp
      c_newxog.cpp
      c_particle_fire.cpp
      c_particle_smokegrenade.cpp
      c_particle_system.cpp
      c_physbox.cpp
      c_physicsprop.cpp
      c_physmagnet.cpp
      c_pixel_visibility.cpp
      c_plasma.cpp
      c_playerresource.cpp
      c_point_camera.cpp
      c_point_commentary_node.cpp
      c_props.cpp
      c_prop_vehicle.cpp
      c_ragdoll_manager.cpp
      c_recipientfilter.cpp
      c_rope.cpp
      c_rumble.cpp
      c_sceneentity.cpp
      c_shadowcontrol.cpp
      c_slideshow_display.cpp
      c_smokestack.cpp
      c_smoke_trail.cpp
      c_soundscape.cpp
      c_spotlight_end.cpp
      c_sprite.cpp
      c_sprite_perfmonitor.cpp
      c_steamjet.cpp
      c_stickybolt.cpp
      c_sun.cpp
      c_te.cpp
      c_team.cpp
      c_tesla.cpp
      c_testtraceline.cpp
      c_test_proxytoggle.cpp
      c_te_armorricochet.cpp
      c_te_basebeam.cpp
      c_te_beamentpoint.cpp
      c_te_beaments.cpp
      c_te_beamfollow.cpp
      c_te_beamlaser.cpp
      c_te_beampoints.cpp
      c_te_beamring.cpp
      c_te_beamringpoint.cpp
      c_te_beamspline.cpp
      c_te_bloodsprite.cpp
      c_te_bloodstream.cpp
      c_te_breakmodel.cpp
      c_te_bspdecal.cpp
      c_te_bubbles.cpp
      c_te_bubbletrail.cpp
      c_te_clientprojectile.cpp
      c_te_decal.cpp
      c_te_dynamiclight.cpp
      c_te_effect_dispatch.cpp
      c_te_energysplash.cpp
      c_te_explosion.cpp
      c_te_fizz.cpp
      c_te_footprint.cpp
      c_te_glassshatter.cpp
      c_te_glowsprite.cpp
      c_te_impact.cpp
      c_te_killplayerattachments.cpp
      c_te_largefunnel.cpp
      c_te_legacytempents.cpp
      c_te_muzzleflash.cpp
      c_te_particlesystem.cpp
      c_te_physicsprop.cpp
      c_te_playerdecal.cpp
      c_te_projecteddecal.cpp
      c_te_showline.cpp
      c_te_smoke.cpp
      c_te_sparks.cpp
      c_te_sprite.cpp
      c_te_spritespray.cpp
      c_te_worlddecal.cpp
      c_tracer.cpp
      c_triggers.cpp
      c_user_message_register.cpp
      c_vehicle_choreo_generic.cpp
      c_vehicle_jeep.cpp
      c_vguiscreen.cpp
      C_WaterLODControl.cpp
      c_world.cpp
      detailobjectsystem.cpp
      dummyproxy.cpp
      EffectsClient.cpp
      entityoriginmaterialproxy.cpp
      entity_client_tools.cpp
      episodic/c_prop_scalable.cpp
      episodic/episodic_screenspaceeffects.cpp
      flashlighteffect.cpp
      functionproxy.cpp
      fx.cpp
      fx_blood.cpp
      fx_cube.cpp
      fx_discreetline.cpp
      fx_envelope.cpp
      fx_explosion.cpp
      fx_fleck.cpp
      fx_impact.cpp
      fx_interpvalue.cpp
      fx_line.cpp
      fx_quad.cpp
      fx_shelleject.cpp
      fx_sparks.cpp
      fx_staticline.cpp
      fx_tracer.cpp
      fx_trail.cpp
      fx_water.cpp
      gametrace_client.cpp
      game_controls/basemodelpanel.cpp
      game_controls/basemodel_panel.cpp
      game_controls/baseviewport.cpp
      game_controls/ClientScoreBoardDialog.cpp
      game_controls/commandmenu.cpp
      game_controls/IconPanel.cpp
      game_controls/intromenu.cpp
      game_controls/MapOverview.cpp
      game_controls/NavProgress.cpp
      game_controls/SpectatorGUI.cpp
      game_controls/teammenu.cpp
      game_controls/vguitextwindow.cpp
      geiger.cpp
      glow_outline_effect.cpp
      glow_overlay.cpp
      history_resource.cpp
      hl2/c_barnacle.cpp
      hl2/c_env_starfield.cpp
      hl2/C_Func_Monitor.cpp
      hl2/c_func_tankmortar.cpp
      hl2/c_rotorwash.cpp
      hl2/c_script_intro.cpp
      hl2/c_waterbullet.cpp
      hl2/hud_autoaim.cpp
      hl2/hud_credits.cpp
      hl2/hud_health.cpp
      hl2/hud_weaponselection.cpp
      hl2mp/hud_deathnotice.cpp
      hltvcamera.cpp
      hud.cpp
      hud_animationinfo.cpp
      hud_basechat.cpp
      hud_basetimer.cpp
      hud_bitmapnumericdisplay.cpp
      hud_closecaption.cpp
      hud_element_helper.cpp
      hud_hintdisplay.cpp
      hud_lcd.cpp
      hud_msg.cpp
      hud_numericdisplay.cpp
      hud_pdump.cpp
      hud_redraw.cpp
      hud_vehicle.cpp
      hud_voicestatus.cpp
      initializer.cpp
      interpolatedvar.cpp
      in_camera.cpp
      in_main.cpp
      in_mouse.cpp
      IsNPCProxy.cpp
      lampbeamproxy.cpp
      lamphaloproxy.cpp
      mathproxy.cpp
      matrixproxy.cpp
      menu.cpp
      message.cpp
      movehelper_client.cpp
      mp3player.cpp
      mumble.cpp
      newpostprocess.cpp
      newrenderer.cpp
      NextBot/C_NextBot.cpp
      panelmetaclassmgr.cpp
      particlemgr.cpp
      particlesphererenderer.cpp
      particles_attractor.cpp
      particles_ez.cpp
      particles_localspace.cpp
      particles_new.cpp
      particles_simple.cpp
      particle_collision.cpp
      particle_litsmokeemitter.cpp
      particle_proxies.cpp
      particle_simple3d.cpp
      perfvisualbenchmark.cpp
      physics.cpp
      physics_main_client.cpp
      physpropclientside.cpp
      playerandobjectenumerator.cpp
      playerspawncache.cpp
      prediction.cpp
      proxyentity.cpp
      ProxyHealth.cpp
      proxyplayer.cpp
      proxypupil.cpp
      ragdoll.cpp
      recvproxy.cpp
      rendertexture.cpp
      replay/cdll_replay.cpp
      replay/replaycamera.cpp
      ScreenSpaceEffects.cpp
      simple_keys.cpp
      sixense/in_sixense.cpp
      sixense/in_sixense_gesture_bindings.cpp
      smoke_fog_overlay.cpp
      splinepatch.cpp
      spritemodel.cpp
      stdafx.cpp
      studio_stats.cpp
      texturescrollmaterialproxy.cpp
      text_message.cpp
      timematerialproxy.cpp
      toggletextureproxy.cpp
      toolframework_client.cpp
      train.cpp
      vgui_avatarimage.cpp
      vgui_basepanel.cpp
      vgui_bitmapbutton.cpp
      vgui_bitmapimage.cpp
      vgui_bitmappanel.cpp
      vgui_centerstringpanel.cpp
      vgui_consolepanel.cpp
      vgui_debugoverlaypanel.cpp
      vgui_fpspanel.cpp
      vgui_game_viewport.cpp
      vgui_grid.cpp
      vgui_int.cpp
      vgui_loadingdiscpanel.cpp
      vgui_messagechars.cpp
      vgui_netgraphpanel.cpp
      vgui_schemevisualizer.cpp
      vgui_slideshow_display_screen.cpp
      vgui_video.cpp
      vgui_video_player.cpp
      view.cpp
      viewangleanim.cpp
      ViewConeImage.cpp
      viewdebug.cpp
      viewpostprocess.cpp
      viewrender.cpp
      view_beams.cpp
      view_effects.cpp
      view_scene.cpp
      warp_overlay.cpp
      WaterLODMaterialProxy.cpp
      weapons_resource.cpp
      weapon_selection.cpp
      WorldDimsProxy.cpp)

# GameUI2 (GameUI2_linux32.mak)
bms_project(GameUI2 shlib game gameui2 game/bin/GameUI2
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=GameUI2 BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED GAMEUI_EXPORTS VERSION_SAFE_STEAM_API_INTERFACES VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ./ ../vgui2/include ../vgui2/controls ../common/GameUI
      ../gameui
    PACKAGES
      OPENSSL PNG ZLIB STEAM SDL ICONV
    LINKS
      tier1 interfaces vpklib bitmap dmxloader mathlib
      matsys_controls tier2 tier3 vgui_controls vtf libjpeg
      libtier0 libvstdlib darwin_cryptopp
    FLAGS
      -fvisibility=hidden
    SOURCES
      GameConsole.cpp
      GameConsoleDialog.cpp
      GameUIBasePanel.cpp
      GameUIConfirmationPanel.cpp
      GameUIMainMenu.cpp
      GameUIOptionsPanel.cpp
      GameUIRootPanel.cpp
      GameUI_Interface.cpp
      HybridButton.cpp
      MainMenuMusic.cpp
      RunGameEngine.cpp
      Sys_Utils.cpp
      VGuiSystemModuleLoader.cpp
      ../public/tier0/memoverride.cpp
      ../public/vgui_controls/vgui_controls.cpp)

# BlackMesaUI (BlackMesaUI_linux32.mak)
bms_moc(BlackMesaUIEngineClient.h moc_BlackMesaUIEngineClient.cpp -DNDEBUG -D_REENTRANT -DQT_NO_DEBUG -DQT_QUICK_LIB -DQT_SVG_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_GUI_LIB -DQT_CORE_LIB -D_DLL_EXT=.so)
bms_moc(BlackMesaUIInstance.h moc_BlackMesaUIInstance.cpp -DNDEBUG -D_REENTRANT -DQT_NO_DEBUG -DQT_QUICK_LIB -DQT_SVG_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_GUI_LIB -DQT_CORE_LIB -D_DLL_EXT=.so)
bms_moc(BlackMesaUIRenderer.h moc_BlackMesaUIRenderer.cpp -DNDEBUG -D_REENTRANT -DQT_NO_DEBUG -DQT_QUICK_LIB -DQT_SVG_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_GUI_LIB -DQT_CORE_LIB -D_DLL_EXT=.so)
bms_moc(BlackMesaUINetworkAccessManager.h moc_BlackMesaUINetworkAccessManager.cpp -DNDEBUG -D_REENTRANT -DQT_NO_DEBUG -DQT_QUICK_LIB -DQT_SVG_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_GUI_LIB -DQT_CORE_LIB -D_DLL_EXT=.so)
bms_moc(BlackMesaUIMacDisplays.h moc_BlackMesaUIMacDisplays.cpp -DNDEBUG -D_REENTRANT -DQT_NO_DEBUG -DQT_QUICK_LIB -DQT_SVG_LIB -DQT_QML_LIB -DQT_NETWORK_LIB -DQT_GUI_LIB -DQT_CORE_LIB -D_DLL_EXT=.so)
bms_project(BlackMesaUI shlib game blackmesaui game/bin/BlackMesaUI
    DEFINES
      NDEBUG _REENTRANT QT_NO_DEBUG QT_QUICK_LIB
      QT_SVG_LIB QT_QML_LIB QT_NETWORK_LIB QT_GUI_LIB
      QT_CORE_LIB _DLL_EXT=.so
    INCLUDES
      .
    PACKAGES
      QT5 SDL
    FRAMEWORKS
      OpenGL AppKit
    SOURCES
      BlackMesaUI.cpp
      BlackMesaUIEngineClient.cpp
      BlackMesaUIInstance.cpp
      BlackMesaUIRenderer.cpp
      BlackMesaQuickImageProvider.cpp
      BlackMesaUINetworkAccessManager.cpp
      BlackMesaEngineKeyCodes.cpp
      ${CMAKE_BINARY_DIR}/generated/BlackMesaUI/moc_BlackMesaUIEngineClient.cpp
      ${CMAKE_BINARY_DIR}/generated/BlackMesaUI/moc_BlackMesaUIInstance.cpp
      ${CMAKE_BINARY_DIR}/generated/BlackMesaUI/moc_BlackMesaUIRenderer.cpp
      ${CMAKE_BINARY_DIR}/generated/BlackMesaUI/moc_BlackMesaUINetworkAccessManager.cpp
      ${CMAKE_BINARY_DIR}/generated/BlackMesaUI/qrc_BlackMesaUI.cpp
      cocoa_gl_context.mm
      BlackMesaUIMacDisplays.cpp
      ${CMAKE_BINARY_DIR}/generated/BlackMesaUI/moc_BlackMesaUIMacDisplays.cpp)

# vaudio_vorbis (vaudio_vorbis_linux32.mak)
bms_project(vaudio_vorbis shlib game vaudio_vorbis game/bin/vaudio_vorbis
    DEFINES
      NDEBUG _DLL_EXT=.so
    INCLUDES
      ../public
    PACKAGES
      VORBIS OGG ICONV
    LINKS
      tier1 libtier0
    FLAGS
      -fvisibility=hidden
    SOURCES
      VorbisStream.cpp
      ../public/tier0/memoverride.cpp)

# video_services (video_services_linux32.mak)
bms_project(video_services shlib game video game/bin/video_services
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=video_services BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve
      _POSIX=1 POSIX=1 _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ${BMS_SDL_INCLUDES}
    PACKAGES
      ICONV
    FRAMEWORKS
      CoreGraphics Carbon
    LINKS
      tier1 interfaces tier2 tier3 libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      ../public/tier0/memoverride.cpp
      videoservices.cpp)

# video_quicktime
bms_project(video_quicktime shlib game video game/bin/video_quicktime
    DEFINES
      NDEBUG DLLNAME=video_quicktime _DLL_EXT=.so
    INCLUDES
      . ../public ../public/tier0 ../public/tier1
      ../common
    PACKAGES
      ICONV
    FRAMEWORKS
      AVFoundation CoreMedia CoreVideo AudioToolbox Foundation
    LINKS
      tier1 tier2 interfaces libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden
    SOURCES
      video_quicktime/avfoundation_video.mm
      ../public/tier0/memoverride.cpp)

# libtometal (togl_linux32.mak)
bms_project(libtometal shlib game tometal game/bin/libtometal
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=tometal BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED TOGL_DLL_EXPORT _snprintf=use_Q_snprintf_instead VPCGAMECAPS=VALVE
      SOURCE1=1 VPCGAME=valve _POSIX=1 POSIX=1
      DX_TO_METAL_ABSTRACTION _DLL_EXT=.so
    INCLUDES
      ../common ../public ../public/tier0 ../public/tier1
      ../ ../thirdparty/SDL2
    PACKAGES
      SDL ICONV
    FRAMEWORKS
      AppKit Metal QuartzCore IOSurface OpenGL CoreGraphics CoreVideo
    LINKS
      tier1 interfaces tier2 mathlib libtier0 libvstdlib
    FLAGS
      -fvisibility=hidden ${BMS_METAL_MIN}
    CXXFLAGS
      -fobjc-arc
    LINKFLAGS
      ${BMS_METAL_MIN}
    SOURCES
      ../public/tier0/memoverride.cpp
      ../togl/linuxwin/dx9asmtogl2.cpp
      mtld3d9.mm
      mtldevice.mm
      mtlresources.mm
      mtlshaders.mm
      mtlinterop.mm
      mtlxlatcache.cpp
      glsltomsl.cpp
      d3dx.cpp
      mtldebug.cpp)

# shaderapimetal (shaderapidx9_linux32.mak)
bms_project(shaderapimetal shlib game materialsystem/shaderapidx9 game/bin/shaderapimetal
    DEFINES
      VPC NDEBUG GNUC POSIX
      COMPILER_GCC _POSIX DLLNAME=shaderapimetal BINK_VIDEO
      GL_GLEXT_PROTOTYPES DX_TO_GL_ABSTRACTION USE_SDL DEV_BUILD
      FRAME_POINTER_OMISSION_DISABLED SHADERAPIDX9 SHADER_DLL_EXPORT _snprintf=use_Q_snprintf_instead
      VPCGAMECAPS=VALVE SOURCE1=1 VPCGAME=valve _POSIX=1
      POSIX=1 DX_TO_METAL_ABSTRACTION _DLL_EXT=.so
    INCLUDES
      ../../common ../../public ../../public/tier0 ../../public/tier1
      ../ ../../thirdparty/SDL2
    PACKAGES
      SDL ICONV
    LINKS
      tier1 interfaces bitmap mathlib tier2 bzip2
      libtier0 libvstdlib libtometal
    FLAGS
      -fvisibility=hidden ${BMS_METAL_MIN}
    LINKFLAGS
      ${BMS_METAL_MIN}
    SOURCES
      ../../public/filesystem_helpers.cpp
      ../../public/tier0/memoverride.cpp
      colorformatdx8.cpp
      cvballoctracker.cpp
      hardwareconfig.cpp
      meshbase.cpp
      meshdx8.cpp
      shaderapibase.cpp
      shaderapidx8.cpp
      shaderdevicebase.cpp
      shaderdevicedx8.cpp
      shadershadowdx8.cpp
      texturedx8.cpp
      TransitionTable.cpp
      vertexdecl.cpp
      vertexshaderdx8.cpp
      winutils.cpp)

if(TARGET bms_linux)
  set_property(TARGET bms_linux APPEND PROPERTY LINK_DEPENDS "${CMAKE_SOURCE_DIR}/launcher_main/black_mesa_osx.plist")
endif()

