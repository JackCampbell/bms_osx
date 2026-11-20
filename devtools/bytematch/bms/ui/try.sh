#!/bin/bash
# Compile a standalone C++ snippet with recipe r3 (scout g++-4.8) and disassemble it.
# usage: try.sh file.cpp [symbol-regex]
# Env: IMAGE, FLAGS (override the compile flags).
set -e
FASTAS=${FASTAS:-1}
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  AS_ARGS=(-v "$I386AS":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
  AS_ARGS=()
fi
FLAGS=${FLAGS:--m32 -march=i686 -msse -mfpmath=sse -O2 -fno-strict-aliasing -ffast-math -fno-omit-frame-pointer -fpredictive-commoning -funswitch-loops -fPIC -finline-functions -fno-tree-vectorize -fvisibility=hidden -std=c++11}
D=$(cd "$(dirname "$1")" && pwd); F=$(basename "$1")
docker run --rm --cpus 2 --name ui-r2-try-$$ --platform linux/amd64 -v "$D":/t "${AS_ARGS[@]}" -w /t "$IMAGE" bash -c \
  "g++-4.8 $FLAGS -c $F -o /tmp/t.o && objdump -d -r --no-show-raw-insn -C /tmp/t.o" \
  | awk -v pat="${2:-.}" '/^[0-9a-f]+ </{show = ($0 ~ pat)} show'
