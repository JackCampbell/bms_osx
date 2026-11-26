#!/bin/bash
# Integration 11 Windows pass (report only): clean rebuild of the measured modules, then measurement.
#   usage: win_int11.sh <worktree> [FC FD FA FB]
# A cloned headless prefix windows/prefix-int11 (cp -c -R prefix-int10) whose Jenkins src link points at
# <worktree>; stream outputs in windows/int11-out/F?/. One prefix, streams in sequence. The Windows builders
# track no dependencies and this round changes public/datamap.h, so every stream starts from empty output
# directories (module and library sources all recompiled); nothing is reused from integration 9 or 10.
set -uo pipefail
WT=${1:?worktree}; shift
STREAMS=${*:-FC FD FA FB}
W=/Volumes/Expansion/mac-ports/blackmesa-work/windows
export BMS_INT9_PREFIX=$W/prefix-int11 BMS_WINEPREFIX=$W/prefix-int11
export BMS_INT9_PDB=${BMS_INT11_PDB:-${TMPDIR:-/tmp}/bms-int11-pdb}
cd "$WT" || exit 1
[ "$(cd "$BMS_INT9_PREFIX/drive_c/Jenkins/workspace/bms_win32/src" && pwd -P)" = "$(pwd -P)" ] ||
  { echo "prefix-int11 src link does not point at $WT" >&2; exit 1; }

b() { echo "\$ build9.py $*"; python3 -u devtools/bytematch/bms/win9/build9.py "$@" || echo "BUILD9-FAILED rc=$? : $*"; }

FC_MODS="engine gameui vgui2 vguimatsurface serverbrowser launcher launcher_main unitlib shaderapiempty soundemittersystem stdshader_dbg scenefilecache replay dedicated"
FD_MODS="stdshader_dx9 vphysics materialsystem studiorender shaderapidx9 tier0 vstdlib datacache inputsystem filesystem_stdio vvis_launcher vtex_launcher"
FD_TOOLS="captioncompiler AdminServer elementviewer"

for S in $STREAMS; do
  export BMS_INT9_OUT=$W/int11-out/$S
  mkdir -p "$BMS_INT9_OUT/measure"
  log=$BMS_INT9_OUT/build.log
  start=$(date +%s)
  {
  case $S in
    FC) MODS=$FC_MODS; MFLAG=
        # shellcheck disable=SC2086
        b --clean $MODS ;;
    FD) MODS="$FD_MODS $FD_TOOLS"; MFLAG=--r1
        # win/build.py's --clean cannot rmtree the Release symlinks: start from an empty stream dir instead.
        rm -rf "$BMS_INT9_OUT/Release"
        # shellcheck disable=SC2086
        b --r1 $MODS ;;
    FA) MODS=server_bms; MFLAG=; b --clean server_bms ;;
    FB) MODS=client_bms; MFLAG=; b --clean client_bms ;;
  esac
  echo "== measure $S: $MODS"
  # shellcheck disable=SC2086
  python3 -u devtools/bytematch/bms/win9/measure9.py $MFLAG $MODS | tee "$BMS_INT9_OUT/measure_table.md"
  } > "$log" 2>&1
  echo "$S done in $(( $(date +%s) - start ))s; failures: $(grep -cE 'BUILD9-FAILED|FAILED|rc=[1-9]|error [A-Z]+[0-9]+' "$log")"
done
WINE_BIN=$(python3 -c "import sys;sys.path.insert(0,'devtools/bytematch/bms/win');import build;print(build.WINE_BIN)")
WINEPREFIX=$BMS_INT9_PREFIX "$WINE_BIN/wineserver" -k 2>/dev/null   # this prefix only
echo "all streams done"
