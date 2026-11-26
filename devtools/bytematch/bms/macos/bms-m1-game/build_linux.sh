#!/bin/bash
# Linux i386 rebuild for this lane. OUT is forced under bms-m1-game.
# Clone int12 objects, then rebuild only the named projects (client/server).
set -euo pipefail
SRC=$(cd "$(dirname "$0")/../../../../.." && pwd)
HERE="$SRC/devtools/bytematch/bms/linux"
INT12=/Volumes/Expansion/mac-ports/blackmesa-work/int12
OUT=/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-game
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
ARCH=${ARCH:--m32 -march=i686 -msse -mfpmath=sse}
EXTRA=${EXTRA:--fPIC -finline-functions -fno-tree-vectorize}
JOBS=${JOBS:-3}
CPUS=${CPUS:-2}
TARGET=${TARGET:-objs}
STD=${STD:-gnu++11}
VAR=${1:-int3-i3}
shift || true
case "$OUT" in
  /Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-game) ;;
  *) echo "refusing to build outside bms-m1-game: OUT=$OUT" >&2; exit 1 ;;
esac
[ "$CPUS" = 2 ] && [ "$JOBS" -ge 1 ] && [ "$JOBS" -le 3 ] || { echo "CPUS must be 2 and JOBS 1..3" >&2; exit 1; }
V="$OUT/$VAR"
mkdir -p "$V/lib" "$V/game" "$V/logs" "$OUT/objs"
if [ ! -e "$OUT/objs/.cloned-from-int12" ]; then
  echo "cloning int12 objects into $OUT/objs"
  rm -rf "$OUT/objs"
  cp -c -R "$INT12/objs" "$OUT/objs"
  touch "$OUT/objs/.cloned-from-int12"
fi
python3 "$HERE/plan.py" --src "$SRC" "$@" > "$V/plan.tsv"
[ -d "$STANDINS/lib" ] && cp -R "$STANDINS/lib/." "$V/lib/"
. "$HERE/standin_mounts.sh"
MOUNTS+=(-v "$OUT/objs:$OUT/objs")
B=/Volumes/Expansion/mac-ports/blackmesa-work
if [ -d "$INT12/inputs" ]; then
  MOUNTS+=(-e BMS_UI_INPUTS=/bms-ui
    -v "$INT12/inputs:/bms-ui:ro"
    -v "$B/ui-r2/qt-5.9.9:/bms-ui/qt:ro"
    -v "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/thirdparty/qt-5.9.x-linux-x86-g++-32/lib:/bms-ui/qt-lib:ro")
fi
while IFS=$'\t' read -r project makefile kind config output suffix flags; do
  case "$project" in ''|'#'*) continue ;; esac
  [ "$suffix" = - ] && suffix=
  name="obj_${VAR}${suffix}"
  target="$OUT/objs/${project//\//_}_$name"
  mkdir -p "$target"
  ln -sfn "$target" "$SRC/$project/$name"
done < "$V/plan.tsv"
if [ "${FASTAS:-0}" = 1 ]; then
  [ "$TARGET" = objs ] || { echo "FASTAS=1 needs TARGET=objs" >&2; exit 1; }
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  MOUNTS+=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
echo "build $VAR: $(grep -c . "$V/plan.tsv") projects, JOBS=$JOBS TARGET=$TARGET; logs in $V/logs"
start=$(date +%s)
docker run --rm --platform linux/amd64 --cpus "$CPUS" --name "bms-m1-game-$VAR-$$" \
  -v "$SRC":/workspace/src \
  -v "$V/lib":/workspace/src/lib \
  -v "$V/game":/workspace/game \
  -v "$V":/out \
  "${MOUNTS[@]}" \
  -v "$HERE/build_in_image.sh":/build_in_image.sh:ro \
  -v "$HERE/image_env.sh":/image_env.sh:ro \
  -v "$HERE/tu_flags.mk":/tu_flags.mk:ro \
  -e VAR="$VAR" -e JOBS="$JOBS" -e TARGET="$TARGET" -e ARCH="$ARCH" -e EXTRA="$EXTRA" -e STD="$STD" \
  "$IMAGE" bash /build_in_image.sh > "$V/logs/build.log" 2>&1 || true
awk -F'\t' 'BEGIN{printf "%-34s %-6s %3s %5s %5s %-7s %5s\n","project","config","rc","objs","fail","output","secs"}
  {printf "%-34s %-6s %3s %5s %5s %-7s %5s\n",$1,$3,$4,$5,$6,$7,$8; o+=$5; f+=$6; if($7=="missing")m++}
  END{printf "total: %d objects, %d failed TUs, %d outputs missing\n",o,f,m}' "$V/logs/summary.tsv"
echo "elapsed $(( $(date +%s) - start ))s"
awk -F'\t' '$4 != 0 || $6 != 0 || $7 == "missing" { bad=1 } END { exit bad }' "$V/logs/summary.tsv"
