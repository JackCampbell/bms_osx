#!/bin/bash
# Runs inside the scout SDK container. Builds the smoke plugin and qemu shim.
#   /harness  this lane directory (read-only)
#   /sdk      `git archive 0d8dceea mp/src/public mp/src/common
#             mp/src/lib/public/linux32/tier1.a` of the Source SDK 2013 repo
#   /retail   Linux binaries depot (for libtier0_srv.so / libvstdlib_srv.so)
#   /build    output dir
set -eu
P=/harness/plugin
SDK=/sdk/mp/src
cd /build

gcc-4.8 -m32 -O2 -fPIC -shared -o qemushim.so $P/qemushim.c -ldl

# The retail libraries have no SONAME, so DT_NEEDED records the path exactly
# as given on the link line: link them by bare file name from the cwd.
ln -sf /retail/bin/libtier0_srv.so libtier0_srv.so
ln -sf /retail/bin/libvstdlib_srv.so libvstdlib_srv.so
g++-4.8 -m32 -O2 -fPIC -std=gnu++0x -march=pentium4 -msse2 -mfpmath=sse \
    -fno-strict-aliasing -Wno-invalid-offsetof \
    -DGNUC -DPOSIX -D_POSIX -DLINUX -D_LINUX -DCOMPILER_GCC -DNDEBUG \
    -D_DLL_EXT=.so -DVPROF_LEVEL=1 -DRAD_TELEMETRY_DISABLED -DNO_MALLOC_OVERRIDE \
    -I$SDK/public -I$SDK/public/tier0 -I$SDK/public/tier1 -I$SDK/common \
    -c $P/smokeplugin.cpp -o smokeplugin.o
g++-4.8 -m32 -shared -static-libgcc -Wl,-z,defs -o smokeplugin.so smokeplugin.o \
    $SDK/lib/public/linux32/tier1.a libtier0_srv.so libvstdlib_srv.so -ldl -lpthread
rm -f libtier0_srv.so libvstdlib_srv.so smokeplugin.o
readelf -d smokeplugin.so | grep NEEDED
ls -la /build
