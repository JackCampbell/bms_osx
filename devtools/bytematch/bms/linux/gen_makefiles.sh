#!/bin/bash
# Generate the Linux VPC makefiles for every first-party module of Black Mesa build 26713286
# (client and _srv configurations), their static libraries, and the SDK 2013 MP hl2mp game
# projects, by running the tree's own devtools/bin/vpc_linux in the scout SDK image.
#
# usage: gen_makefiles.sh [-n]      (-n: print the docker/VPC commands only)
# Env:   SRC (tree root, default this checkout), IMAGE, GAME (game VPC flag, default hl2mp;
#        set GAME=bms once game/server/server_bms.vpc exists and projects.vgc lists it).
#
# The VPC invocations (run from /workspace/src inside the image):
#   vpc_linux /linux32            /f /nop4 +<engine projects> /mksln bms_engine
#   vpc_linux /linux32 /dedicated /f /nop4 +<engine projects> /mksln bms_engine_srv
#   vpc_linux /linux32            /f /nop4 /hl2mp +server +client /mksln bms_game
#   vpc_linux /linux32 /dedicated /f /nop4 /hl2mp +server /mksln bms_game_srv
# /dedicated defines $DEDICATED (-DDEDICATED -DSWDS, USE_VALVE_BINDIR=1, _srv.so names, the
# [!$DEDICATED] file exclusions) and writes <proj>_linux32_srv.mak next to <proj>_linux32.mak.
# Game projects run separately because a game flag changes VPCGAME for every project in the run.
# vpc_linux exits silently unless /proc/cpuinfo reports SSE, hence the fake_cpuinfo mount.
# The generated *.mak / *.vpc_crc / *.project files are git-ignored.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
GAME=${GAME:-hl2mp}
DRY=0; [ "${1:-}" = "-n" ] && DRY=1

# Retail modules (bin/*.so, launchers) whose source is in the tree (modules.tsv), plus every
# static library their LIBFILES reference.
MODULES="tier0 vstdlib engine dedicated datacache materialsystem studiorender vphysics
  soundemittersystem scenefilecache shaderapiempty replay filesystem_stdio inputsystem launcher
  togl shaderapidx9 stdshader_dbg stdshader_dx9 vgui_dll vguimatsurface gameui serverbrowser
  bsppack bugreporter_filequeue bugreporter_public serverplugin_empty sourcevr vtex_dll
  video_services dedicated_main launcher_main"
LIBS="tier1 tier2 tier3 mathlib appframework bitmap vtf dmxloader choreoobjects bzip2
  matsys_controls vgui_controls vgui_surfacelib shaderlib particles replay_common vpklib jpeglib
  lzma raytrace ivp_physics havana_constraints hk_base hk_math ivp_compactbuilder"
SRVONLY="tier0 vstdlib engine dedicated datacache materialsystem studiorender vphysics
  soundemittersystem scenefilecache shaderapiempty replay $LIBS"

plus() { for p in $*; do printf '+%s ' "$p"; done; }
CMDS="cd /workspace/src
./devtools/bin/vpc_linux /linux32 /f /nop4 $(plus $MODULES $LIBS) /mksln bms_engine
./devtools/bin/vpc_linux /linux32 /dedicated /f /nop4 $(plus $SRVONLY) /mksln bms_engine_srv
./devtools/bin/vpc_linux /linux32 /f /nop4 /$GAME +server +client /mksln bms_game
./devtools/bin/vpc_linux /linux32 /dedicated /f /nop4 /$GAME +server /mksln bms_game_srv"

if [ $DRY = 1 ]; then echo "$CMDS"; exit 0; fi
mkdir -p "$SRC/obj_logs"
# VPC's /mksln step checks that prebuilt link inputs exist; mount the stand-ins as build_tree.sh does.
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
MOUNTS=()
for d in thirdparty/libedit-3.1/src/.libs thirdparty/telemetry/lib; do
  if [ -d "$STANDINS/$d" ]; then
    mkdir -p "$SRC/$d"
    MOUNTS+=(-v "$STANDINS/$d:/workspace/src/$d:ro")
  fi
done
docker run --rm --platform linux/amd64 -v "$SRC":/workspace/src "${MOUNTS[@]}" \
  -v "$HERE/fake_cpuinfo":/proc/cpuinfo:ro "$IMAGE" bash -c "
    set -e
    $(echo "$CMDS" | sed 's/$/ >> \/workspace\/src\/obj_logs\/vpc.log 2>\&1 || echo VPC_FAILED: \$?/')
  " | tee -a "$SRC/obj_logs/vpc.log"
rm -f "$SRC"/bms_engine*.mak "$SRC"/bms_game*.mak
echo "$(grep -c 'Saving makefile' "$SRC/obj_logs/vpc.log") makefiles written; log: $SRC/obj_logs/vpc.log"
grep -iE 'error|warning|can.t|missing' "$SRC/obj_logs/vpc.log" | sort | uniq -c | head -40 || true
