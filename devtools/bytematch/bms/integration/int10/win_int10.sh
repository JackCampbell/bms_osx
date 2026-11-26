#!/bin/bash
# Integration 10 Windows pass: incremental rebuild of what the merged changes touch, then measurement.
#   usage: win_int10.sh <worktree> [FC FD FA FB]
# Starts from int9's stream outputs cloned (cp -c -R int9-out/F?/Release) into windows/int10-out/F?/ and a
# cloned headless prefix windows/prefix-int10 whose Jenkins src link points at <worktree>. One prefix,
# streams in sequence. Changed TUs are recompiled (the builders track no dependencies, so the list below is
# explicit), libraries re-archived and the measured modules relinked with the lanes' own builders.
set -uo pipefail
WT=${1:?worktree}; shift
STREAMS=${*:-FC FD FA FB}
W=/Volumes/Expansion/mac-ports/blackmesa-work/windows
export BMS_INT9_PREFIX=$W/prefix-int10 BMS_WINEPREFIX=$W/prefix-int10
export BMS_INT9_PDB=${TMPDIR:-/tmp}/bms-int10-pdb
cd "$WT" || exit 1

SERVER_FILES=$(printf 'game/server/%s,' ai_basenpc.cpp bms/ai_basemarine.cpp bms/bot_zombie.cpp bms/npc_apache.cpp \
  bms/npc_gargantua.cpp bms/npc_gonarcMortar.cpp bms/npc_gonarch.cpp bms/npc_nihi_Ballz.cpp bms/npc_nihi_Shield.cpp \
  bms/npc_plantlight.cpp bms/npc_protozoan.cpp bms/npc_puffballfungus.cpp bms/npc_snark.cpp bms/npc_tentacle.cpp \
  bms/npc_xen_grunt.cpp bms/npc_xentacle.cpp bms/npc_xentree.cpp bms/npc_xenturret.cpp bms/npc_xontroller.cpp \
  bms/npc_xort.cpp hl2/func_tank.cpp player.cpp props.cpp)game/shared/bms/bms_weapon_base_ironsights.cpp,game/shared/bms/te_bullet.cpp
CLIENT_FILES=game/client/c_baseflex.cpp,game/client/hl2mp/hud_deathnotice.cpp,game/client/viewrender.cpp,game/shared/bms/bms_weapon_base_ironsights.cpp,game/shared/bms/te_bullet.cpp,common/imageutils.cpp
SHADER_FILES=$(printf 'materialsystem/stdshaders/%s.cpp,' gb4way gbbrush gbeyes gbprop gbprop_debug gbskin gbskin_debug \
  lightmapped_4wayblend_dx9_helper lightmappedgeneric_dx9_helper skin_dx9_helper vertexlitgeneric_dx9_helper \
  debugmorphaccumulator_dx9 morphaccumulate_dx9 morphweight_dx9)
SHADER_FILES=${SHADER_FILES%,}

b() { echo "\$ build9.py $*"; python3 -u devtools/bytematch/bms/win9/build9.py "$@" || echo "BUILD9-FAILED rc=$? : $*"; }

FC_MODS="engine gameui vgui2 vguimatsurface serverbrowser launcher launcher_main unitlib shaderapiempty soundemittersystem stdshader_dbg scenefilecache replay dedicated"

for S in $STREAMS; do
  export BMS_INT9_OUT=$W/int10-out/$S
  mkdir -p "$BMS_INT9_OUT/measure"
  log=$BMS_INT9_OUT/build.log
  [ "${FULL:-0}" = 1 ] && log=$BMS_INT9_OUT/build_full.log
  start=$(date +%s)
  {
  # FULL=1 (FC FA FB): second pass after the vgui_controls header changes (Panel.h and friends): every
  # source of the stream's modules and their libraries is recompiled.
  case ${FULL:-0}$S in
    1FC) # shellcheck disable=SC2086
      b --clean $FC_MODS; MODS=$FC_MODS; MFLAG= ;;
    1FA) b --clean server_bms; MODS=server_bms; MFLAG= ;;
    1FB) b --clean client_bms; MODS=client_bms; MFLAG= ;;
    1*) echo "FULL=1 is for FC FA FB only"; MODS=; MFLAG= ;;
    *) case $S in
    FC)
      b --files tier1/KeyValues.cpp --link tier1
      b --no-compile --deps-existing engine
      b --files common/imageutils.cpp --link --deps-existing gameui
      b --no-compile --deps-existing vgui2
      b --files vguimatsurface/MatSystemSurface.cpp,vguimatsurface/TextureDictionary.cpp --link --deps-existing vguimatsurface
      for m in serverbrowser launcher launcher_main unitlib shaderapiempty soundemittersystem stdshader_dbg scenefilecache; do
        b --no-compile --deps-existing $m
      done
      b --files replay/sv_fileservercleanup.cpp,common/imageutils.cpp --link --deps-existing replay
      b --no-compile --deps-existing dedicated
      MODS=$FC_MODS
      MFLAG= ;;
    FD)
      b --r1 --files tier1/KeyValues.cpp --link tier1
      b --r1 --files tier0/commandline.cpp --link --reuse-deps tier0
      b --r1 --files vstdlib/jobthread.cpp --link --reuse-deps vstdlib
      b --r1 --files "$SHADER_FILES" --link --reuse-deps stdshader_dx9
      for m in vphysics materialsystem studiorender shaderapidx9 datacache inputsystem filesystem_stdio vvis_launcher vtex_launcher; do
        b --r1 --no-compile --reuse-deps $m
      done
      MODS="stdshader_dx9 vphysics materialsystem studiorender shaderapidx9 tier0 vstdlib datacache inputsystem filesystem_stdio vvis_launcher vtex_launcher"
      MFLAG=--r1 ;;
    FA)
      b --files tier1/KeyValues.cpp --link tier1
      b --files "$SERVER_FILES" --link --deps-existing server_bms
      MODS=server_bms; MFLAG= ;;
    FB)
      b --files tier1/KeyValues.cpp --link tier1
      b --files "$CLIENT_FILES" --link --deps-existing client_bms
      MODS=client_bms; MFLAG= ;;
    esac ;;
  esac
  echo "== measure $S: $MODS"
  # shellcheck disable=SC2086
  python3 -u devtools/bytematch/bms/win9/measure9.py $MFLAG $MODS | tee "$BMS_INT9_OUT/measure_table.md"
  } >> "$log" 2>&1
  echo "$S done in $(( $(date +%s) - start ))s; failures: $(grep -cE 'BUILD9-FAILED|FAILED|rc=[1-9]|error [A-Z]+[0-9]+' "$log")"
done
WINE_BIN=$(python3 -c "import sys;sys.path.insert(0,'devtools/bytematch/bms/win');import build;print(build.WINE_BIN)")
WINEPREFIX=$BMS_INT9_PREFIX "$WINE_BIN/wineserver" -k 2>/dev/null   # this prefix only
echo "all streams done"
