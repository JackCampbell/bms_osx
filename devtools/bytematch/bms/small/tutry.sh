#!/bin/bash
# Compile one TU exactly as a build_tree.sh variant did (its make log's compile line), optionally
# with another source file in its place and extra flags, in the i386 scout SDK image; then print
# the object's .text function order (address, size, name).
# usage: tutry.sh <log> <src rel path> <out.o> [alt source file] [-- extra gcc flags]
#   e.g. tutry.sh obj_bms/small5a/logs/tier1__tier1_linux32_srv.log tier1/convar.cpp \
#          obj_logs/cv/a.o /tmp/convar_try.cpp -- -fdump-tree-fnsplit-details
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
FASTAS=${FASTAS:-1}
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
FA=()
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  FA=(-v "$I386AS":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
fi
LOG=$1; REL=$2; OUT=$3; shift 3
ALT=; [ $# -gt 0 ] && [ "$1" != -- ] && { ALT=$1; shift; }
[ "${1:-}" = -- ] && shift
XF="$*"
line=$(grep -m1 -- "-c /workspace/src/$REL " "$LOG" | sed 's/^.*&& g++-4.8/g++-4.8/')
[ -n "$line" ] || { echo "no compile line for $REL in $LOG" >&2; exit 1; }
proj=$(dirname "$REL")
mkdir -p "$(dirname "$OUT")"
OUTABS=$(cd "$(dirname "$OUT")" && pwd)/$(basename "$OUT")
line=$(echo "$line" | sed -E "s# -MMD -MP -MF [^ ]+ -MT [^ ]+ -o [^ ]+ # -o /out/$(basename "$OUT") #")
MNT=(-v "$SRC":/workspace/src -v "$(dirname "$OUTABS")":/out "${FA[@]+"${FA[@]}"}")
[ -n "$ALT" ] && MNT+=(-v "$(cd "$(dirname "$ALT")" && pwd)/$(basename "$ALT")":/workspace/src/$REL:ro)
docker run --rm --platform linux/amd64 --cpus "${CPUS:-2}" --name "bms-small-tutry-$$" "${MNT[@]}" -w /workspace/src/$proj "$IMAGE" \
  bash -c "cd /out && $line $XF" 2>&1 | grep -v "^$" | head -20 || true
/opt/homebrew/opt/llvm/bin/llvm-nm -n -S --defined-only "$OUTABS" | awk '$3 ~ /[tTW]/ {print $1, $2, $4}'
