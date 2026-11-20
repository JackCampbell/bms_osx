#!/bin/bash
# model.sh <file.cpp> [...]: compile reduced model TUs (paths relative to the tree, or absolute inside it)
# with the server flags in one container; writes <file>.o and <file>.err next to each source.
# A model directory may hold its own copy of a header (quote includes search the source's directory first).
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
CMD=$(cat "$HERE/compile_cmd.txt")
CMD=${CMD/-gdwarf-4 -g2/}
LOG=$TREE/obj_logs/cbw3; mkdir -p "$LOG"
script=$(mktemp "$LOG/model.XXXX")
echo 'cd /workspace/src/game/server' > "$script"
for f in "$@"; do
  a=$(cd "$(dirname "$f")" && pwd)/$(basename "$f"); rel=${a#$TREE/}; b=${rel%.cpp}
  c=${CMD//@SRC@//workspace/src/$rel}
  c=${c//@OBJ@//workspace/src/$b.o}
  echo "( $c ${EXTRA:-} > /workspace/src/$b.err 2>&1 || echo FAIL $rel )" >> "$script"
done
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
FA_ARGS=()
if [ "${FASTAS:-0}" = "1" ]; then
  FA_ARGS=(-v "$I386AS:/i386as:ro" -e COMPILER_PATH=/i386as)
fi
docker run --rm --cpus ${CPUS:-2} --name bms-cbw3-model-$$ --platform linux/amd64 -v "$TREE":/workspace/src "${FA_ARGS[@]}" "$IMAGE" \
  bash -c "cat /workspace/src/${script#$TREE/} | xargs -d '\n' -P ${JOBS:-2} -I{} bash -c '{}'"
rm -f "$script"
