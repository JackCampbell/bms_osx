#!/bin/bash
# Compile one stdshader_dx9 TU outside the obj_r tree (about 10 s) and diff one function against retail.
# usage: one.sh <tu> <symbol regex>   Env: DUMP="extra gcc flags" (e.g. "-g -fdump-rtl-bbro-details" for
# bbtrace.sh), N=<lines> to print that many differing lines. Output: obj_logs/one/<tu>.{o,diff}.
cd "$(dirname "$0")/../../../.."
F=$1; S=$2; L=devtools/bytematch/bms/linux; mkdir -p obj_logs/one
FASTAS_ARGS=()
IMG=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
if [ "${FASTAS:-1}" = 1 ]; then
  I386AS="${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}"
  IMG=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  FASTAS_ARGS=(-v "$I386AS:/i386as:ro" -e COMPILER_PATH=/i386as)
fi
docker run --rm --cpus 2 --name bms-rgb-one-$F-$$ --platform linux/amd64 -e F=$F -e DUMP="$DUMP" -v "$PWD":/workspace/src -v "$PWD/$L/fake_cpuinfo":/proc/cpuinfo:ro \
  -v "$PWD/$L/image_env.sh":/image_env.sh:ro "${FASTAS_ARGS[@]}" "$IMG" \
  bash /workspace/src/devtools/bytematch/bms/render/one_cc.sh 2>&1 | grep -E 'error' | head
devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/render-gb/fdiff.py -m dx9 --mask obj_logs/one/$F.o "$S" > obj_logs/one/$F.diff 2>&1
head -1 obj_logs/one/$F.diff | grep -o 'ours=[0-9]* retail=[0-9]*'; echo "masked differing lines: $(grep -c '^  \*' obj_logs/one/$F.diff)"
[ -n "$N" ] && grep '^  \*' obj_logs/one/$F.diff | head -$N; true
