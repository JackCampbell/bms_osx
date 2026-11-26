#!/bin/bash
# Integration 9 build recipe using this lane's APFS-cloned objects.
# Generate the VPC makefiles before running this script.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
LINUX="$HERE/../linux"
OUT=${OUT:-/Volumes/Expansion/mac-ports/blackmesa-work/r3-shaders}
OBJ_ROOT="$OUT/objs"
VAR=int3-i3
V="$OUT/$VAR"
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
TARGET=${TARGET:-all}

if [ "$#" -eq 0 ]; then
  set -- stdshader_dx9 shaderapidx9
fi
mkdir -p "$V/lib" "$V/game" "$V/logs"
python3 "$LINUX/plan.py" --src "$SRC" "$@" > "$V/plan.tsv"
while IFS=$'\t' read -r project makefile kind config output suffix extra; do
  case "$project" in ''|'#'*) continue ;; esac
  [ "$suffix" != - ] || suffix=
  object_dir="obj_$VAR$suffix"
  clone="$OBJ_ROOT/${project//\//_}_$object_dir"
  [ -d "$clone" ] || { echo "Missing cloned directory $clone" >&2; exit 1; }
  link="$SRC/$project/$object_dir"
  if [ -e "$link" ] && [ ! -L "$link" ]; then
    echo "Object directory already exists at $link" >&2
    exit 1
  fi
  ln -sfn "$clone" "$link"
done < "$V/plan.tsv"
if [ -d "$STANDINS/lib" ]; then
  cp -R "$STANDINS/lib/." "$V/lib/"
fi
. "$LINUX/standin_mounts.sh"
docker run --rm --platform linux/amd64 --cpus 2 --name "bms-r3-shaders-linux-$$" \
  -v "$SRC:/workspace/src" -v "$V/lib:/workspace/src/lib" -v "$V/game:/workspace/game" \
  -v "$OBJ_ROOT:$OBJ_ROOT" -v "$V:/out" "${MOUNTS[@]}" \
  -v "$LINUX/build_in_image.sh:/build_in_image.sh:ro" \
  -v "$LINUX/image_env.sh:/image_env.sh:ro" -v "$LINUX/tu_flags.mk:/tu_flags.mk:ro" \
  -e VAR="$VAR" -e JOBS=2 -e TARGET="$TARGET" -e STD=gnu++11 \
  -e 'ARCH=-m32 -march=i686 -msse -mfpmath=sse' \
  -e 'EXTRA=-fPIC -finline-functions -fno-tree-vectorize' \
  "$IMAGE" bash /build_in_image.sh > "$V/logs/build.log" 2>&1
cat "$V/logs/summary.tsv"
awk -F '\t' '$4 != 0 || $7 == "missing" {bad = 1} END {exit bad}' "$V/logs/summary.tsv"
