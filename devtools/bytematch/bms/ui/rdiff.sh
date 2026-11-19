#!/bin/bash
# Diff one compiled function against a retail address (addresses and branch targets normalised).
# usage: rdiff.sh <obj.o> <symbol> <retail.so> <retail addr> <retail size>
set -euo pipefail
O=/opt/homebrew/opt/llvm/bin/llvm-objdump
norm() { sed -E 's/^[[:space:]]*[0-9a-f]+:[[:space:]]*//; s/<[^>]*>//g; s/^(j[a-z]+|calll|jmp)[[:space:]]+0x[0-9a-f]+/\1 T/; s/(-?0x[0-9a-f]+)?\(%ebx\)/X(%ebx)/g; s/0x[0-9a-f]{5,}/ADDR/g; s/[[:space:]]+/ /g; s/ $//' ; }
diff -y -W 140 \
  <($O -d --no-show-raw-insn --start-address=$4 --stop-address=$(( $4 + $5 )) "$3" | sed -n '7,$p' | grep -v -E '^[0-9a-f]+ <[^>]*>:$|^$' | norm) \
  <(read -r sec off sz < <($O -t "$1" | awk -v s="$2" '$NF==s && $3=="F" {print $4, $1, $5; exit}'); \
    $O -d --no-show-raw-insn -j "$sec" --start-address=$((16#$off)) --stop-address=$((16#$off + 16#$sz)) "$1" | sed -n '7,$p' | grep -v -E '^[0-9a-f]+ <[^>]*>:$|^$' | norm | awk '{l[NR]=$0} END{n=NR; while(n>0 && l[n] ~ /^(nop|leal \(%e[sd]i(,%eiz)?\), %e[sd]i|xchgw %ax, %ax)?$/) n--; for(i=1;i<=n;i++) print l[i]}') || true
