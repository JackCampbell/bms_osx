#!/bin/bash
# Run inside the Steam Runtime scout SDK, with the mounts required by smoke/inner.sh.
# /src is the source root, /sdk the smoke SDK export, /plugin an empty build dir,
# /out the run logs, and /debug the unstripped engine and server (or .dbg files).
set -euo pipefail
HERE=/src/devtools/bytematch/bms
SDK=/sdk/mp/src

symbol() {
    local value
    value=$(nm --defined-only "$1" | awk -v name="$2" '$3 == name { print $1 }')
    [[ "$value" =~ ^[[:xdigit:]]+$ ]]
    printf '%s' "$value"
}

ENGINE=/debug/bin/engine_srv.so${DEBUG_SUFFIX:-}
SERVER=/debug/bms/bin/server_srv.so${DEBUG_SUFFIX:-}
export SMOKE_SRCDS_ENV="COMPAT_CRC=$(symbol "$ENGINE" _Z16SendTable_GetCRCv) \
COMPAT_EVENTS=$(symbol "$ENGINE" _ZL18s_GameEventManager) \
COMPAT_STRINGS=$(symbol "$ENGINE" networkStringTableContainerServer) \
COMPAT_CLASSES=$(symbol "$SERVER" _ZN14CServerGameDLL19GetAllServerClassesEv) \
COMPAT_MESSAGES=$(symbol "$SERVER" _ZN14CServerGameDLL18GetUserMessageInfoEiPciRi)"

cd /plugin
sed '/static IBmsCvar \*g_pBmsCvar;/a static void *g_pCompatGameServer;' "$HERE/smoke/plugin/smokeplugin.cpp" |
    sed '/g_pBmsCvar = (IBmsCvar \*)interfaceFactory/a\        g_pCompatGameServer = gameServerFactory("ServerGameDLL010", NULL);' |
    sed '/Msg( "SMOKE_PLUGIN: ServerActivate/a\        CompatProbe(g_pCompatGameServer);' > smokeplugin.cpp
gcc-4.8 -m32 -O2 -fPIC -shared -o qemushim.so "$HERE/smoke/plugin/qemushim.c" -ldl
ln -sf /retail/bin/libtier0_srv.so libtier0_srv.so
ln -sf /retail/bin/libvstdlib_srv.so libvstdlib_srv.so
g++-4.8 -m32 -O2 -fPIC -std=gnu++0x -march=pentium4 -msse2 -mfpmath=sse \
    -fno-strict-aliasing -Wno-invalid-offsetof \
    -DGNUC -DPOSIX -D_POSIX -DLINUX -D_LINUX -DCOMPILER_GCC -DNDEBUG \
    -D_DLL_EXT=.so -DVPROF_LEVEL=1 -DRAD_TELEMETRY_DISABLED -DNO_MALLOC_OVERRIDE \
    -I"$SDK/public" -I"$SDK/public/tier0" -I"$SDK/public/tier1" -I"$SDK/common" \
    -include "$HERE/datatables/runtime_probe.h" -c smokeplugin.cpp -o smokeplugin.o
g++-4.8 -m32 -shared -static-libgcc -Wl,-z,defs -o smokeplugin.so smokeplugin.o \
    "$SDK/lib/public/linux32/tier1.a" libtier0_srv.so libvstdlib_srv.so -ldl -lpthread

cp "${SMOKE_HARNESS:-$HERE/smoke}/inner.sh" /tmp/inner.sh
exec bash /tmp/inner.sh -game bms -console -insecure -nobreakpad -norestart -condebug \
    -nohltv +sv_lan 1 +maxplayers 4 +sv_hibernate_when_empty 0 +map "${1:-credits}"
