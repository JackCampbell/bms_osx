#!/bin/bash
# Make (or refresh) a private test stage for the Metal renderer: an APFS clone of a full staged game,
# with the modules this branch changes replaced from a build directory.
#   stage_metal.sh <build-dir> <stage-dir> [base-game-dir]
# base-game-dir defaults to the integration 22 stage. The clone is made once; later runs only replace
# the modules (removed and copied, never overwritten in place: macOS kills a process whose signed
# binary was modified) and re-sign them ad hoc.
set -euo pipefail
build=$1; stage=$2
base=${3:-/Volumes/Expansion/mac-ports/blackmesa-work/int22/mac-game/game}
if [ ! -d "$stage/bin" ]; then
  mkdir -p "$(dirname "$stage")"
  cp -c -R "$base" "$stage"
fi
modules="bin/libtometal.dylib bin/shaderapimetal.dylib bin/launcher.dylib bin/BlackMesaUI.dylib ${STAGE_EXTRA:-}"
# tometal's shipped shader libraries and pipeline list (shipped.py), when the build has them: only if they match
# this tree (STAGE_UNCHECKED_METAL=1 for an experiment).
here=$(cd "$(dirname "$0")" && pwd)
if ls "$build"/game/bin/tometal_shaders.*.metallib >/dev/null 2>&1 || [ -f "$build/game/bin/tometal_pipelines.bin" ]; then
  if ! python3 "$here/shipped.py" check "$here/../../../../.." "$build/game/bin" && [ "${STAGE_UNCHECKED_METAL:-0}" != 1 ]; then
    echo "stage_metal.sh: the Metal shader libraries or pipeline list do not match this tree; rebuild them with waf" >&2
    exit 1
  fi
fi
if ls "$build"/game/bin/tometal_shaders.*.metallib >/dev/null 2>&1; then
  rm -f "$stage"/bin/tometal_shaders.*.metallib
  cp "$build"/game/bin/tometal_shaders.*.metallib "$stage/bin/"
fi
# The pipelines compiled offline, one archive per GPU architecture (shipped.py build): replaced as a whole.
rm -rf "$stage/bin/tometal_pipelines"
if [ -d "$build/game/bin/tometal_pipelines" ]; then
  cp -R "$build/game/bin/tometal_pipelines" "$stage/bin/"
fi
for f in tometal_pipelines.bin tometal_maprecipes.bin tometal_shipped.json; do
  if [ -f "$build/game/bin/$f" ]; then
    rm -f "$stage/bin/$f"
    cp "$build/game/bin/$f" "$stage/bin/"
  fi
done
for m in $modules; do
  src="$build/game/$m"
  [ -f "$src" ] || { echo "missing $src" >&2; exit 1; }
  rm -f "$stage/$m"
  cp "$src" "$stage/$m"
  # Homebrew paths the build links against become the stage's vendored copies (as stage.py does).
  { otool -L "$stage/$m" | awk 'NR>1 {print $1}' | grep '^/opt/homebrew/' || true; } | while read -r dep; do
    case "$dep" in
      *.framework/*) new="@rpath/${dep#*/lib/}" ;;      # Qt: @rpath/QtQuick.framework/Versions/5/QtQuick
      *) new="@rpath/$(basename "$dep")" ;;
    esac
    install_name_tool -change "$dep" "$new" "$stage/$m" 2>/dev/null
  done
  # stage.py's game rpaths (Qt frameworks live in bin/thirdparty/qt5/lib).
  for rp in @executable_path/bin @executable_path/bin/thirdparty/qt5/lib @loader_path @loader_path/thirdparty/qt5/lib; do
    install_name_tool -add_rpath "$rp" "$stage/$m" 2>/dev/null || true
  done
  codesign --force --sign - "$stage/$m" 2>/dev/null
done
# BlackMesaUI adds the Video options' Renderer row to the retail page at runtime. Remove the frozen copy of that
# page earlier versions of this script wrote (only ours: it names the row's cvar), as stage.py does.
old_override="$stage/bms/custom/zz_macport/ui/themes/default/routeview-video.qml"
if [ -f "$old_override" ] && [ ! -L "$old_override" ] && grep -q mat_renderer_mac "$old_override"; then
  rm -f "$old_override"
fi
echo "staged: $stage"
