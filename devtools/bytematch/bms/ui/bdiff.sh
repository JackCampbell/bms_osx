#!/bin/bash
# Diff one BlackMesaUI function of variant <var> against retail (address and size from the inventory).
# usage: bdiff.sh <var> <obj basename> <mangled symbol>
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/BlackMesaUI.so
read -r addr size < <(awk -F'\t' -v s="$3" '$5==s{print $1, $2; exit}' "$HERE/crowbar/BlackMesaUI/functions.tsv")
[ -n "$addr" ] || { echo "no retail entry for $3" >&2; exit 1; }
"$HERE/rdiff.sh" "$SRC/blackmesaui/obj_$1/$2.o" "$3" "$R" "$addr" "$size"
