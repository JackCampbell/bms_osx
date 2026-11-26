#!/bin/bash
# Rebuild owned Linux TUs into this lane's OUT. Never writes int12/.
set -euo pipefail
SRC=/Users/yashsingh/.t3/worktrees/source-engine/t3-85cf10fc-c4d45a019733f51c
HERE="$SRC/devtools/bytematch/bms/linux"
OUT=/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-engine
VAR=int3-i3
V="$OUT/$VAR"
JOBS=3
CPUS=2
TARGET=objs
FASTAS=1
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
ARCH="-m32 -march=i686 -msse -mfpmath=sse"
EXTRA="-fPIC -finline-functions -fno-tree-vectorize"
STD=gnu++11
case "$OUT" in
  /Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-engine) ;;
  *) echo "refusing to build outside the lane OUT: $OUT" >&2; exit 1 ;;
esac
mkdir -p "$V/lib" "$V/game" "$V/logs"
python3 "$HERE/plan.py" --src "$SRC" engine engine_srv dedicated vphysics \
  studiorender launcher soundemittersystem scenefilecache > "$V/plan.tsv"
. "$HERE/standin_mounts.sh"
MOUNTS+=(-v "$OUT/objs:$OUT/objs")
MOUNTS+=(-v "$I386AS":/i386as:ro -e COMPILER_PATH=/i386as)
while IFS=$'\t' read -r project makefile kind config output suffix flags; do
  case "$project" in ''|'#'*) continue ;; esac
  [ "$suffix" = - ] && suffix=
  name="obj_${VAR}${suffix}"
  target="$OUT/objs/${project//\//_}_$name"
  mkdir -p "$target"
  ln -sfn "$target" "$SRC/$project/$name"
done < "$V/plan.tsv"
echo "linux proof $VAR: $(grep -c . "$V/plan.tsv") projects, JOBS=$JOBS"
start=$(date +%s)
docker run --rm --platform linux/amd64 --cpus "$CPUS" --name "bms-m1-engine-$VAR-$$" \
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
