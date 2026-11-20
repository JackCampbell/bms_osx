#!/bin/bash
# Compile single game/client TUs with the client compile line of a build_tree.sh variant and its
# existing precompiled header, into a temporary directory (the variant's objects are untouched).
#
# usage: tu_check.sh [-k] [-p] <variant> <path relative to game/client> ...
#   -k keeps the objects (prints the directory)
#   -p rebuilds the precompiled header first (needed after editing a header it includes: GCC uses a
#      stale .gch without checking header times); only allowed with SRC set to another tree
# Env: NAME (container name, default bms-client-tucheck-$$), CPUS (default 2), IMAGE, SRC (tree to compile, e.g. an
#      APFS clone holding obj_bms/<variant>/logs and the PCH; default: this tree), XFLAGS (extra
#      compiler flags, e.g. "--param inline-unit-growth=200"), NOPCH=1 (drop the forced cbase.h
#      include, for TUs the VPC builds without the precompiled header, e.g. ../../common/imageutils.cpp).
set -euo pipefail
KEEP=0; PCH=0
while [ "${1:-}" = -k ] || [ "${1:-}" = -p ]; do
  [ "$1" = -k ] && KEEP=1; [ "$1" = -p ] && PCH=1; shift
done
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
SRC=${SRC:-$TREE}
if [ $PCH = 1 ] && [ "$(cd "$SRC" && pwd)" = "$TREE" ]; then
  echo "-p would overwrite this tree's build PCH; use SRC=<clone>" >&2; exit 1
fi
VAR=${1:?usage: tu_check.sh [-k] <variant> <file.cpp> ...}; shift
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
LOG="$SRC/obj_bms/$VAR/logs/game_client__client_linux32_bms.log"
OBJ="obj_${VAR}_client_bms"
TPL=$(grep -m1 -E "^echo \"-P-- .*g\+\+-4\.8 .* -c /workspace/src/game/client/[^ ]+\.cpp -include /workspace/src/game/client/$OBJ/cbase\.h" "$LOG" \
  | sed -E 's/^echo "-P-- [^"]*"; mkdir -p [^ ]+ && //')
[ -n "$TPL" ] || { echo "no PCH compile line in $LOG" >&2; exit 1; }
PCHLINE=$(grep -m1 -E '^echo "---- cbase\.h \[PCH\] ----"' "$LOG" | sed -E 's/^echo "[^"]*"; //')
TMP=$(mktemp -d "$SRC/game/client/tucheck.XXXXXX")
SCRIPT="$TMP/run.sh"
# FAST=1: cc1plus from the amd64 scout image (Rosetta instead of qemu, ~3x faster) with its own PCH in
# obj_<variant>a64_client_bms, then the i386 image's `as` (retail's jump relaxation) assembles the .s files.
FAST=${FAST:-0}
if [ "$FAST" = 1 ]; then
  A64OBJ="obj_${VAR}a64_client_bms"
  mkdir -p "$SRC/game/client/$A64OBJ"
  cp "$SRC/game/client/$OBJ/cbase.h" "$SRC/game/client/$A64OBJ/cbase.h"
  [ -s "$SRC/game/client/$A64OBJ/cbase.h.gch" ] || PCH=1
  PCHLINE=${PCHLINE//$OBJ/$A64OBJ}
  TPL=${TPL//$OBJ\/cbase.h/$A64OBJ/cbase.h}
fi
{
  echo "cd /workspace/src/game/client; rc=0"
  [ $PCH = 1 ] && echo "$PCHLINE || exit 1"
  for f in "$@"; do
    b=$(basename "$f" .cpp)
    echo "$TPL" | sed -E \
      -e "s# -MMD -MP -MF [^ ]+ -MT [^ ]+ # #" \
      -e "s# -o [^ ]+\.o # -o $(basename "$TMP")/$b.$([ "$FAST" = 1 ] && echo 's -S' || echo o) #" \
      -e "s# -c /workspace/src/game/client/[^ ]+\.cpp # -c /workspace/src/game/client/$f #" \
      -e "$([ "${NOPCH:-0}" = 1 ] && echo 's# -include [^ ]+/cbase\.h##' || echo 's#^##')" \
      -e "s#\$# ${XFLAGS:-} || rc=1#"
  done
  echo 'exit $rc'
} > "$SCRIPT"
rc=0
if [ "$FAST" = 1 ]; then
  docker run --rm --cpus "${CPUS:-2}" --name "${NAME:-bms-client-tucheck-$$}" --platform linux/amd64 \
    -v "$SRC":/workspace/src registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 \
    bash "/workspace/src/game/client/$(basename "$TMP")/run.sh" || rc=$?
  docker run --rm --cpus "${CPUS:-2}" --name "${NAME:-bms-client-tucheck-$$}-as" --platform linux/amd64 \
    -v "$TMP":/out -w /out "$IMAGE" bash -c 'for s in *.s; do [ -e "$s" ] && as --32 -o "${s%.s}.o" "$s"; done; rm -f *.s' || rc=$?
else
docker run --rm --cpus "${CPUS:-2}" --name "${NAME:-bms-client-tucheck-$$}" --platform linux/amd64 \
  -v "$SRC":/workspace/src "$IMAGE" bash "/workspace/src/game/client/$(basename "$TMP")/run.sh" || rc=$?
fi
ls -l "$TMP"/*.o 2>/dev/null | awk '{print $5, $NF}'
if [ $KEEP = 1 ]; then echo "objects in $TMP"; else rm -rf "$TMP"; fi
exit $rc
