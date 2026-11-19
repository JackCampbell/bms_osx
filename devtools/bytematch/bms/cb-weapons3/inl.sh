#!/bin/bash
# usage: inl.sh <tu> <function substring> : compile with -fdump-ipa-inline-details (variant <VAR>dump)
# and print GCC's inline summary size for the function plus each inline decision about it.
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
V=${VAR:-cbw3}dump
VAR=$V EXTRA='-fdump-ipa-inline-details' JOBS=1 "$HERE/cc.sh" "$1" | head -20
f="$TREE/game/server/obj_$V/$(basename "$1" .cpp).cpp.048i.inline"
grep -A3 "^Inline summary for .*$2" "$f" | grep -E "summary|self size" | head -4
grep -E "^Considering .*$2|^ Inlined into|^ not inlinable|^  not inlinable" "$f" | grep -A1 "$2" | head -12
