#!/bin/bash
# Compact view of a lane TU: datatables fragment and the annotated decompile without boilerplate noise.
# usage: show.sh LINK
HERE=$(cd "$(dirname "$0")" && pwd)
L=$(printf '%04d' "$1")
for f in "$HERE"/../datatables/cpp/client/init_${L}_*.cpp; do [ -f "$f" ] && sed -n '6,$p' "$f"; done
grep -v -E 'WARNING|^$|^  [a-z].* [a-zA-Z_]*Stack_[0-9a-f]+( \[[0-9a-fx]+\])?;$|^  uRam00c....... = (0|0x7f7fffff);$|^  undefined[0-9]* [a-zA-Z]+_[0-9a-f]+;$' \
  /Volumes/Expansion/mac-ports/blackmesa-work/ccl-npc-weapons/dec/${L}_*.c
