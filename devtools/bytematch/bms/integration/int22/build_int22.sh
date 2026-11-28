#!/bin/bash
# Integration 22 wrapper around build_tree.sh (adapted from int21/build_int21.sh):
# - stages OUT under /Volumes/Expansion/mac-ports/blackmesa-work/int22
# - mounts the UI-module inputs (Qt 5.9.9 SDK, retail Qt libraries, rcc, retail shaders, rebuilt Xiph) at /bms-ui
# - links <proj>/obj_<variant><suffix> to OUT/objs (APFS clones of int21 objects, see prepare_objs.py) and mounts OUT/objs at the same path inside Docker
#   so worktree obj_int3-i3* symlinks resolve both inside Docker and on macOS host
# - enforces --rm --cpus 2, JOBS <= 3 and container prefix int22
set -euo pipefail
SRC=/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-22
HERE="$SRC/devtools/bytematch/bms/linux"
VAR=${1:?usage: build_int22.sh <variant> [id ...]}; shift
OUT=${OUT:-/Volumes/Expansion/mac-ports/blackmesa-work/int22}
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
ARCH=${ARCH:--m32 -march=i686 -msse -mfpmath=sse}
EXTRA=${EXTRA:--fPIC -finline-functions -fno-tree-vectorize}
JOBS=${JOBS:-3}
CPUS=${CPUS:-2}
TARGET=${TARGET:-all}
STD=${STD:-gnu++11}
# RUN=<tag> gives a compile pass its own plan and log directory, so that objs passes over
# different modules can run in parallel containers (object directories stay obj_<VAR>*).
V="$OUT/$VAR${RUN:+-$RUN}"
if [ -n "${RUN:-}${ONLY:-}" ] && [ "$TARGET" != objs ]; then echo "RUN and ONLY need TARGET=objs" >&2; exit 1; fi
case "$OUT" in
  /Volumes/Expansion/mac-ports/blackmesa-work/int22) ;;
  *) echo "refusing to build outside int22: OUT=$OUT" >&2; exit 1 ;;
esac
[ "$CPUS" = 2 ] && [ "$JOBS" -ge 1 ] && [ "$JOBS" -le 3 ] || { echo "CPUS must be 2 and JOBS 1..3" >&2; exit 1; }
if [ "$TARGET" != objs ] && [ ! -f "$STANDINS/STANDINS.txt" ]; then
  echo "no stand-ins in $STANDINS; run standins.sh" >&2; exit 1
fi
mkdir -p "$V/lib" "$V/game" "$V/logs"
python3 "$HERE/plan.py" --src "$SRC" "$@" > "$V/plan.tsv"
# ONLY=<regex> (objs passes) keeps the matching makefiles, so that parallel passes share no object directory.
[ -z "${ONLY:-}" ] || { awk -F'\t' -v only="$ONLY" '/^#/ || $2 ~ only' "$V/plan.tsv" > "$V/plan.only" && mv "$V/plan.only" "$V/plan.tsv"; }
[ -d "$STANDINS/lib" ] && cp -R "$STANDINS/lib/." "$V/lib/"
. "$HERE/standin_mounts.sh"
MOUNTS+=(-v "$OUT/objs:$OUT/objs")
# UI modules (bms-r5-ui-modules): staged under $OUT/inputs by stage_ui_inputs.sh.
B=/Volumes/Expansion/mac-ports/blackmesa-work
MOUNTS+=(-e BMS_UI_INPUTS=/bms-ui
  -v "$OUT/inputs:/bms-ui:ro"
  -v "$B/ui-r2/qt-5.9.9:/bms-ui/qt:ro"
  -v "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/thirdparty/qt-5.9.x-linux-x86-g++-32/lib:/bms-ui/qt-lib:ro")
while IFS=$'\t' read -r project makefile kind config output suffix flags; do
  case "$project" in ''|'#'*) continue ;; esac
  [ "$suffix" = - ] && suffix=
  name="obj_${VAR}${suffix}"
  target="$OUT/objs/${project//\//_}_$name"
  mkdir -p "$target"
  ln -sfn "$target" "$SRC/$project/$name"
done < "$V/plan.tsv"
if [ "${FASTAS:-0}" = 1 ]; then
  [ "$TARGET" = objs ] || { echo "FASTAS=1 needs TARGET=objs; link with a normal run" >&2; exit 1; }
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  MOUNTS+=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
echo "build $VAR: $(grep -c . "$V/plan.tsv") projects, JOBS=$JOBS CPUS=$CPUS TARGET=$TARGET FASTAS=${FASTAS:-0} STD=$STD; logs in $V/logs"
start=$(date +%s)
docker run --rm --platform linux/amd64 --cpus "$CPUS" --name "${CNAME:-int22}-$VAR-${RUN:-all}-$$" \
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
