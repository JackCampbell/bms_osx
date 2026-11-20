#!/bin/bash
# Compile variant copies of one engine TU in a single container with the TU's real command line
# (taken from a MAKE_VERBOSE log), then fdiff one function of each against retail.
# usage: pvar.sh <cmdlog> <tu> <symbol-regex> <variant.cpp> ...
#   cmdlog: make log holding the "g++-4.8 ... -c /workspace/src/engine/<tu>.cpp" line; for PCH TUs its
#   trailing "-include <objdir>/<pch>.h" is kept, so that object dir's .gch must be current
#   (make -n -W /workspace/src/engine/<tu>.cpp ... prints the line)
#   variants: files anywhere under the worktree; objects land next to them as <variant>.o
# RETAIL_SUFFIX="" compares against engine.so (with RMAP for names), default engine_srv.so.
set -euo pipefail
cd "$(dirname "$0")/../../../.."
L=$PWD; LOG=$1; TU=$2; SYM=$3; shift 3
CMD=$(grep -o "g++-4.8 [^;]*-c /workspace/src/engine/$TU.cpp\( -include [^ ]*\)\?" "$LOG" | head -1)
[ -n "$CMD" ] || { echo "no command for $TU in $LOG"; exit 1; }
CMD=$(echo "$CMD" | sed -e 's/ -MMD -MP -MF [^ ]* -MT [^ ]*//' -e "s# -o [^ ]* -c /workspace/src/engine/$TU.cpp##")
S=""
for v in "$@"; do
  r=$(cd "$(dirname "$v")" && pwd)/$(basename "$v"); r=${r#$L/}
  S="$S $CMD -o /workspace/src/${r%.cpp}.o -c /workspace/src/$r & "
done
IMG=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
FA=()
if [ "${FASTAS:-0}" = 1 ]; then   # amd64 cc1plus + i386 as (fbuild.sh); a PCH must come from the same image
  IMG=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  FA=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
docker run --rm --cpus "${CPUS:-2}" --name "engine-r3-pvar-$$" --platform linux/amd64 -v "$L":/workspace/src \
  -v "$L/devtools/bytematch/bms/linux/image_env.sh":/image_env.sh:ro "${FA[@]+"${FA[@]}"}" \
  "$IMG" \
  bash -c ". /image_env.sh; cd /workspace/src/engine; $S wait" 2>&1 | grep -E 'error' | head -20 || true
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/engine${RETAIL_SUFFIX-_srv}.so
for v in "$@"; do
  out=$(devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/engine/fdiff.py "$R" "${v%.cpp}.o" "$SYM" 3000 || true)
  echo "$v: $(echo "$out" | head -1 | grep -o 'ours=.*') differing lines $(echo "$out" | grep -c '^\*' || true)"
done
