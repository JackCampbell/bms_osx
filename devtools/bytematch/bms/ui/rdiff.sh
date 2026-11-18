#!/bin/bash
# Diff one compiled function against a retail address (addresses and branch targets normalised).
# usage: rdiff.sh <obj.o> <symbol> <retail.so> <retail addr> <retail size>
set -euo pipefail
O=/opt/homebrew/opt/llvm/bin/llvm-objdump
norm() { sed -E 's/^ *[0-9a-f]+:\s*//; s/<[^>]*>//g; s/0x[0-9a-f]{5,}/ADDR/g; s/[[:space:]]+/ /g; s/ $//' ; }
diff -y -W 140 \
  <($O -d --no-show-raw-insn --start-address=$4 --stop-address=$(( $4 + $5 )) "$3" | sed -n '7,$p' | norm) \
  <($O -d --no-show-raw-insn "$1" --disassemble-symbols="$2" | sed -n '7,$p' | norm) || true
