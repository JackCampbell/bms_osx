#!/bin/bash
# Compile a variant of a stdshader_dx9 TU and score one function against retail.
# usage: var.sh <tag> <variant.cpp> <symbol regex>
# The variant is compiled as materialsystem/stdshaders/gbxv_<tag>.cpp (removed afterwards). Prints
# ours/retail size, masked differing lines and differing lines of the call sequence (calls.py --seq --virt).
# Output: obj_logs/one/gbxv_<tag>.{o,diff,seq}.
cd "$(dirname "$0")/../../../.."
T=$1; V=$2; S=$3; F=gbxv_$T
cp "$V" materialsystem/stdshaders/$F.cpp
export IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
out=$(devtools/bytematch/bms/render-gb/one.sh $F "$S")
rm -f materialsystem/stdshaders/$F.cpp
M=$(/opt/homebrew/opt/llvm/bin/llvm-nm obj_logs/one/$F.o | awk '{print $NF}' | grep -E "$S" | head -1)
devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/render-gb/calls.py -m dx9 --virt --seq obj_logs/one/$F.o "$M" > obj_logs/one/$F.seq 2>&1
echo "$T: $(echo $out | tr '\n' ' ') seqdiff=$(grep -c '^[-+][^-+]' obj_logs/one/$F.seq)"
