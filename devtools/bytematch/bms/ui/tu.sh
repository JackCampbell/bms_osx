#!/bin/bash
# Recompile one TU with its logged compile command (obj_logs/build_<proj>_<var>.log) into
# <projdir>/obj_<var>/ and disassemble the given symbols. Faster than a project rebuild.
# usage: tu.sh <proj log name, e.g. vguimatsurface_o3> <file.cpp> [symbol ...]
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
FASTAS=${FASTAS:-1}
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
if [ "$FASTAS" = 1 ]; then
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
  AS_ARGS=(-v "$I386AS":/i386as:ro -e COMPILER_PATH=/i386as)
else
  IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
  AS_ARGS=()
fi
LOG=$SRC/obj_logs/build_$1.log; TU=$2; shift 2
line=$(grep -E "^echo \"---- $TU ----\"" "$LOG" | head -1 | sed -E 's/^echo "[^"]*"; mkdir -p [^ ]+ && //')
[ -n "$line" ] || { echo "no compile command for $TU in $LOG" >&2; exit 1; }
pdir=$(echo "$line" | grep -oE 'PROJECTDIR=[^ ]+' | cut -d= -f2)
obj=$(echo "$line" | grep -oE ' -o [^ ]+' | awk '{print $2}')
docker run --rm --cpus 2 --name ui-r2-tu-$$ --platform linux/amd64 -v "$SRC":/workspace/src -v "$HERE/../linux/fake_cpuinfo":/proc/cpuinfo:ro \
  -v "$HERE/../linux/image_env.sh":/image_env.sh:ro "${AS_ARGS[@]}" \
  "$IMAGE" bash -c ". /image_env.sh; cd $pdir && $line" 2>&1 | grep -E 'error' | head -5 || true
o="${pdir#/workspace/src/}/$obj"
for s in "$@"; do
  /opt/homebrew/opt/llvm/bin/llvm-objdump -d --no-show-raw-insn "$SRC/$o" --disassemble-symbols="$s" | sed -n '5,$p'
done
