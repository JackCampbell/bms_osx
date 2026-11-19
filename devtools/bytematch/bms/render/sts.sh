#!/bin/bash
# Rebuild shaderapidx8.o (amd64 image) and report it against a base result plus listed functions.
# usage: sts.sh <base json> <symbol> ...   prints: ours retail differing-lines symbol
cd "$(dirname "$0")/../../../.."
P=devtools/bytematch/.venv-bms/bin/python; B=$1; shift
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0} JOBS=1 devtools/bytematch/bms/render/tu.sh shaderapidx9 shaderapidx8 2>&1 | grep -E 'error|^shaderapidx8'
$P devtools/bytematch/bms/render/regress.py "$B" obj_logs/tu/last.json 2>&1 | grep '^shaderapidx8'
for s in "$@"; do
  $P devtools/bytematch/bms/render/fdiff.py -m shaderapidx9 --mask --full materialsystem/shaderapidx9/obj_r/shaderapidx8.o "$s" > obj_logs/one_sts.diff 2>&1
  echo "$(head -1 obj_logs/one_sts.diff | grep -o 'ours=[0-9]* retail=[0-9]*') $(grep -c '^\*' obj_logs/one_sts.diff) $s"
done
