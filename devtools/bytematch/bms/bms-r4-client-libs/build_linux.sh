#!/bin/bash
# Relink selected modules against the lane's private clone of int10 objects.
set -euo pipefail
SRC=$(cd "$(dirname "$0")/../../../.." && pwd)
HERE="$SRC/devtools/bytematch/bms/linux"
VAR=${1:?usage: build_linux.sh <variant> [id ...]}; shift
OUT=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r4-client-libs
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
ARCH=${ARCH:--m32 -march=i686 -msse -mfpmath=sse}
EXTRA=${EXTRA:--fPIC -finline-functions -fno-tree-vectorize}
JOBS=2
CPUS=2
TARGET=${TARGET:-all}
STD=${STD:-gnu++11}
V="$OUT/$VAR"
if [ "$TARGET" != objs ] && [ ! -f "$STANDINS/STANDINS.txt" ]; then
  echo "no stand-ins in $STANDINS; run standins.sh" >&2; exit 1
fi
mkdir -p "$V/lib" "$V/game" "$V/logs"
python3 "$HERE/plan.py" --src "$SRC" "$@" > "$V/plan.tsv"
[ -d "$STANDINS/lib" ] && cp -R "$STANDINS/lib/." "$V/lib/"
. "$HERE/standin_mounts.sh"
MOUNTS+=(-v "$OUT/objs:$OUT/objs")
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
docker run --rm --platform linux/amd64 --cpus "$CPUS" --name "bms-r4-client-libs-$VAR-$$" \
  -v "$SRC":/workspace/src \
  -v "$V/lib":/workspace/src/lib \
  -v "$V/game":/workspace/game \
  -v "$V":/out \
  "${MOUNTS[@]}" \
  -v "$HERE/build_in_image.sh":/build_in_image.sh:ro \
  -v "$HERE/image_env.sh":/image_env.sh:ro \
  -v "$HERE/tu_flags.mk":/tu_flags.mk:ro \
  -e VAR="$VAR" -e JOBS="$JOBS" -e TARGET="$TARGET" -e ARCH="$ARCH" -e EXTRA="$EXTRA" -e STD="$STD" \
  "$IMAGE" bash /build_in_image.sh > "$V/logs/build.log" 2>&1
awk -F'\t' 'BEGIN{printf "%-34s %-6s %3s %5s %5s %-7s %5s\n","project","config","rc","objs","fail","output","secs"}
  {printf "%-34s %-6s %3s %5s %5s %-7s %5s\n",$1,$3,$4,$5,$6,$7,$8; o+=$5; f+=$6; if($7=="missing")m++}
  END{printf "total: %d objects, %d failed TUs, %d outputs missing\n",o,f,m}' "$V/logs/summary.tsv"
echo "elapsed $(( $(date +%s) - start ))s"
awk -F'\t' '$4 != 0 || $6 != 0 || $7 == "missing" { bad=1 } END { exit bad }' "$V/logs/summary.tsv"
