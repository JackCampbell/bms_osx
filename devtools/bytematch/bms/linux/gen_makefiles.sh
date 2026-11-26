#!/bin/bash
# Generate the Linux VPC makefiles for every first-party module of Black Mesa build 26713286
# (client and _srv configurations), their static libraries, and the SDK 2013 MP hl2mp game
# projects, by running Valve's VPC in the scout SDK image.
#
# usage: gen_makefiles.sh [-n]      (-n: print the docker/VPC commands only)
# Env:   SRC (tree root, default this checkout), IMAGE, FORCE=1 (regenerate even when VPC's CRC
#        check says a makefile is current; needed after switching VPC binaries),
#        VPC (default: the leak's external/vpc built by build_vpc.sh, built on demand;
#        VPC=sdk uses the tree's SDK 2013 devtools/bin/vpc_linux, which ignores PCH settings),
#        CNAME (container name prefix),
#        GAME (game VPC flag, default hl2mp; set GAME=bms once game/server/server_bms.vpc exists
#        and vpc_scripts/projects.vgc + default.vgc list it).
#
# The VPC invocations (run from /workspace/src inside the image):
#   vpc_linux /linux32            /nop4 +<engine projects> /mksln bms_engine
#   vpc_linux /linux32 /dedicated /nop4 +<engine projects> /mksln bms_engine_srv
#   vpc_linux /linux32            /nop4 /hl2mp +server +client /mksln bms_game
#   vpc_linux /linux32 /dedicated /nop4 /hl2mp +server /mksln bms_game_srv
# (/f added with FORCE=1). /dedicated defines $DEDICATED (-DDEDICATED -DSWDS,
# USE_VALVE_BINDIR=1, _srv.so names, the [!$DEDICATED] file exclusions) and writes
# <proj>_linux32_srv.mak next to <proj>_linux32.mak. Game projects run separately because a game
# flag changes VPCGAME for every project in the run. VPC exits silently unless /proc/cpuinfo
# reports SSE, hence the fake_cpuinfo mount. The generated *.mak / *.vpc_crc / *.project files
# are git-ignored. Objects depend on their makefile, so a regeneration rebuilds the project.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
GAME=${GAME:-hl2mp}
DRY=0; [ "${1:-}" = "-n" ] && DRY=1
F=; [ "${FORCE:-0}" = 1 ] && F=/f
case "${VPC:-leak}" in
  sdk) VPCBIN=$SRC/devtools/bin/vpc_linux ;;
  leak) VPCBIN=${TOOLS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/vpc}/vpc_linux_leak
        [ -x "$VPCBIN" ] || [ $DRY = 1 ] || VPCBIN=$("$HERE/build_vpc.sh") ;;
  *) VPCBIN=$VPC ;;
esac

# Retail modules (bin/*.so, launchers) whose source is in the tree (modules.tsv), plus every
# static library their LIBFILES reference.
MODULES="tier0 vstdlib engine dedicated datacache materialsystem studiorender vphysics
  soundemittersystem scenefilecache shaderapiempty replay filesystem_stdio inputsystem launcher
  togl shaderapidx9 stdshader_dbg stdshader_dx9 vgui_dll vguimatsurface gameui serverbrowser
  bsppack bugreporter_filequeue bugreporter_public serverplugin_empty sourcevr vtex_dll
  video_services dedicated_main launcher_main"
LIBS="tier1 interfaces tier2 tier3 mathlib appframework bitmap vtf dmxloader choreoobjects bzip2
  matsys_controls vgui_controls vgui_surfacelib shaderlib particles replay_common vpklib jpeglib
  lzma raytrace ivp_physics havana_constraints hk_base hk_math ivp_compactbuilder"
SRVONLY="tier0 vstdlib engine dedicated datacache materialsystem studiorender vphysics
  soundemittersystem scenefilecache shaderapiempty replay dedicated_main $LIBS"

plus() { for p in $*; do printf '+%s ' "$p"; done; }
CMDS="cd /workspace/src
/vpc_linux /linux32 $F /nop4 $(plus $MODULES $LIBS) /mksln bms_engine
/vpc_linux /linux32 /dedicated $F /nop4 $(plus $SRVONLY) /mksln bms_engine_srv
/vpc_linux /linux32 $F /nop4 /$GAME +server +client /mksln bms_game
/vpc_linux /linux32 /dedicated $F /nop4 /$GAME +server /mksln bms_game_srv"

if [ $DRY = 1 ]; then echo "$CMDS"; exit 0; fi
mkdir -p "$SRC/obj_logs"
# VPC drops $File entries that don't exist (and counts them as "files missing"), e.g. the
# gperftools tcmalloc of the launchers; mount the stand-ins as build_tree.sh does.
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
. "$HERE/standin_mounts.sh"
docker run --rm --cpus 2 --platform linux/amd64 ${CNAME:+--name "$CNAME-vpc-$$"} -v "$SRC":/workspace/src "${MOUNTS[@]}" \
  -v "$VPCBIN":/vpc_linux:ro -v "$HERE/fake_cpuinfo":/proc/cpuinfo:ro "$IMAGE" bash -c "
    set -e
    $(echo "$CMDS" | sed 's/$/ >> \/workspace\/src\/obj_logs\/vpc.log 2>\&1 || echo VPC_FAILED: \$?/')
  " | tee -a "$SRC/obj_logs/vpc.log"
rm -f "$SRC"/bms_engine*.mak "$SRC"/bms_game*.mak
echo "$(grep -c 'Saving makefile' "$SRC/obj_logs/vpc.log") makefiles written; log: $SRC/obj_logs/vpc.log"
grep -iE 'error|warning|can.t|missing' "$SRC/obj_logs/vpc.log" | sort | uniq -c | head -40 || true

# These client projects have no entries in the shared VPC project list.
python3 "$SRC/gameui2/gen_linux_makefile.py"
cp "$SRC/blackmesaui/linux.mak.in" "$SRC/blackmesaui/BlackMesaUI_linux32.mak"
cp "$SRC/vaudio_vorbis/linux.mak.in" "$SRC/vaudio_vorbis/vaudio_vorbis_linux32.mak"
