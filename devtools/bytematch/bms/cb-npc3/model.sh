#!/bin/bash
# model.sh <file.cpp> [...]: compile reduced model TUs (paths relative to the tree, or absolute inside it)
# with the server flags in one container; writes <file>.o and <file>.err next to each source.
# A model directory may hold its own copy of a header (quote includes search the source's directory first).
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
FASTAS=${FASTAS:-1}
IMAGE_I386=${IMAGE_I386:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
IMAGE_AMD64=${IMAGE_AMD64:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
IMAGE=${IMAGE:-$IMAGE_I386}
CMD=$(cat "$HERE/compile_cmd.txt")
CMD=${CMD/-gdwarf-4 -g2/}
LOG=$TREE/obj_logs/npc3; mkdir -p "$LOG"
script=$(mktemp "$LOG/model.XXXX")
echo 'cd /workspace/src/game/server' > "$script"
bases=()
for f in "$@"; do
  a=$(cd "$(dirname "$f")" && pwd)/$(basename "$f"); rel=${a#$TREE/}; b=${rel%.cpp}
  bases+=("$b")
  if [ "$FASTAS" = 1 ]; then
    c=${CMD//@SRC@//workspace/src/$rel}
    c=${c//@OBJ@//workspace/src/$b.s}
    c=${c/ -c / -S }
    echo "( rm -f /workspace/src/$b.o /workspace/src/$b.s; $c ${EXTRA:-} > /workspace/src/$b.err 2>&1 || { rm -f /workspace/src/$b.s; echo FAIL $rel; } )" >> "$script"
  else
    c=${CMD//@SRC@//workspace/src/$rel}
    c=${c//@OBJ@//workspace/src/$b.o}
    echo "( rm -f /workspace/src/$b.o; $c ${EXTRA:-} > /workspace/src/$b.err 2>&1 || echo FAIL $rel )" >> "$script"
  fi
done
CCIMAGE=$IMAGE
[ "$FASTAS" = 1 ] && CCIMAGE=$IMAGE_AMD64
extra_mounts=()
[ -f "$HERE/../linux/fake_cpuinfo" ] && extra_mounts+=(-v "$HERE/../linux/fake_cpuinfo:/proc/cpuinfo:ro")
docker run --rm --cpus ${CPUS:-2} --name bms-cbn3-model-$$ --platform linux/amd64 -v "$TREE":/workspace/src ${extra_mounts[@]+"${extra_mounts[@]}"} "$CCIMAGE" \
  bash -c "cat /workspace/src/${script#$TREE/} | xargs -d '\n' -P ${JOBS:-2} -I{} bash -c '{}'"
if [ "$FASTAS" = 1 ]; then
  docker run --rm --cpus ${CPUS:-2} --name bms-cbn3-modelas-$$ --platform linux/amd64 -v "$TREE":/workspace/src "$IMAGE_I386" \
    bash -c 'for b in "$@"; do s="/workspace/src/$b.s"; o="/workspace/src/$b.o"; [ -s "$s" ] && as --32 -o "$o" "$s" && rm -f "$s"; done; true' _ "${bases[@]}"
fi
rm -f "$script"
