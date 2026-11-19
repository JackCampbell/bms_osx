#!/bin/bash
# Call-sequence diff of one BlackMesaUI function of variant <var> against retail (address and size
# from the inventory): direct calls by target name, indirect calls by operand.
# usage: bcalls.sh <var> <obj basename> <mangled symbol>
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
O=/opt/homebrew/opt/llvm/bin/llvm-objdump
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/BlackMesaUI.so
read -r addr size < <(awk -F'\t' -v s="$3" '$5==s{print $1, $2; exit}' "$HERE/crowbar/BlackMesaUI/functions.tsv")
[ -n "$addr" ] || { echo "no retail entry for $3" >&2; exit 1; }
norm() { sed -E 's/@plt//; s/(C|D)[12](E)/\1x\2/g; s/\+0x[0-9a-f]+//'; }
diff <($O -d --no-show-raw-insn --start-address=$addr --stop-address=$((addr + size)) "$R" \
        | awk '/call/ { if (match($0, /<[^>]+>/)) print substr($0, RSTART + 1, RLENGTH - 2); else { sub(/.*call[l]?[ \t]+/, ""); print } }' \
        | grep -v get_pc_thunk | norm) \
     <($O -dr --no-show-raw-insn --disassemble-symbols="$3" "$SRC/blackmesaui/obj_$1/$2.o" \
        | awk '/call/ { pend = 1; ind = ($0 ~ /\*/); if (ind) { sub(/.*call[l]?[ \t]+/, ""); print; pend = 0 } next }
               pend && /R_386_PLT32|R_386_PC32/ { print $NF; pend = 0 }' \
        | grep -v get_pc_thunk | norm)
